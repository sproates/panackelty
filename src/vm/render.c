#include "render.h"

#include "buffer.h"
#include "schema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Language value rendering, including exact decimal scale and escaped display forms. */

static bool render_decimal(Buffer *b, const Decimal *d);

static bool render_decimal(Buffer *b, const Decimal *d)
{
    char *raw = pn_big_string(&d->coefficient);
    if (!raw) {
        return false;
    }
    char *digits = raw;
    bool negative = raw[0] == '-' || d->negative_zero;
    if (raw[0] == '-') {
        digits++;
    }
    size_t n = strlen(digits);
    bool ok = true;
    if (negative) {
        ok = buffer_text(b, "-");
    }
    if (ok && d->exponent >= 0) {
        ok = buffer_text(b, digits);
        for (int i = 0; ok && i < d->exponent; i++) {
            ok = buffer_text(b, "0");
        }
    } else if (ok) {
        size_t places = (size_t)(-d->exponent);
        if (places < n) {
            ok = buffer_add(b, digits, n - places) && buffer_text(b, ".") &&
                 buffer_add(b, digits + n - places, places);
        } else {
            ok = buffer_text(b, "0.");
            for (size_t i = n; ok && i < places; i++) {
                ok = buffer_text(b, "0");
            }
            if (ok) {
                ok = buffer_text(b, digits);
            }
        }
    }
    free(raw);
    return ok;
}

static bool render_scalar(Buffer *b, const Value *v, bool display)
{
    char *number = NULL;
    switch (v->kind) {
    case V_STATE:
        return buffer_text(b, "<State>");
    case V_SCOPED:
        switch(v->as.scoped.family) {
        case SCHEMA_SCOPE: return buffer_text(b,"<Scope>");
        case SCHEMA_TASK: return buffer_text(b,"<Task>");
        case SCHEMA_CHANNEL_CONTROL: return buffer_text(b,"<ChannelControl>");
        case SCHEMA_SENDER: return buffer_text(b,"<Sender>");
        case SCHEMA_RECEIVER: return buffer_text(b,"<Receiver>");
        default: return buffer_text(b,"<scoped capability>");
        }
    case V_WORKER_ENDPOINT:
        return buffer_text(b, "<WorkerEndpoint>");
    case V_CLOSURE:
        return buffer_text(b, "<closure>");
    case V_SHA256_CONTEXT:
        return buffer_text(b, "<Sha256Context>");
    case V_GZIP_DECODER:
        return buffer_text(b, "<GzipDecoder>");
    case V_HTTP_STREAM:
        return buffer_text(b, "<HttpStream>");
    case V_DIRECTORY_STAGE:
        return buffer_text(b, "<DirectoryStage>");
    case V_HTTP_CONNECTION:
        return buffer_text(b, "<HttpConnectionState>");
    case V_HTTP_STATE:
        return buffer_text(b, "<HttpServerState>");
    case V_HTTP_WRITER:
        return buffer_text(b, "<HttpResponseState>");
    case V_PATH:
        return buffer_text(b, "<Path>");
    case V_INSTANT:
        return buffer_text(b, "<Instant>");
    case V_DURATION: {
        char *text = pn_big_string(&v->as.integer);
        if (!text) {
            return false;
        }
        bool ok = buffer_text(b, text) && buffer_text(b, "ns");
        free(text);
        return ok;
    }

    case V_NAT:
    case V_INT:
        number = pn_big_string(&v->as.integer);
        if (!number) {
            return false;
        }
        {
            bool ok = buffer_text(b, number);
            free(number);
            return ok;
        }
    case V_UNIT:
        return buffer_text(b, "()");
    case V_RAT: {
        char *n = pn_big_string(&v->as.rational.numerator);
        char *d = pn_big_string(&v->as.rational.denominator);
        bool ok = n && d && buffer_text(b, n) && buffer_text(b, "/") && buffer_text(b, d);
        free(n);
        free(d);
        return ok;
    }
    case V_DEC:
        return render_decimal(b, &v->as.decimal);
    case V_STR:
        if (display && !buffer_text(b, "\"")) {
            return false;
        }
        if (!buffer_add(b, (char *)v->as.bytes.data, v->as.bytes.length)) {
            return false;
        }
        return !display || buffer_text(b, "\"");
    case V_BOOL:
        return buffer_text(b, v->as.boolean ? "true" : "false");
    case V_VOID:
        return buffer_text(b, "void");
    case V_BYTES: {
        if (!buffer_text(b, "bytes(")) {
            return false;
        }
        char hex[3];
        for (size_t i = 0; i < v->as.bytes.length; i++) {
            snprintf(hex, sizeof(hex), "%02x", v->as.bytes.data[i]);
            if (!buffer_text(b, hex)) {
                return false;
            }
        }
        return buffer_text(b, ")");
    }
    default:
        return buffer_text(b, "<value>");
    }
}

/* Only ancestors occupy the traversal stack; wide collections do not need a
 * work item per child. Heap growth failure retains render's existing false /
 * partial-buffer contract. The common shallow case needs no extra allocation. */
typedef struct {
    const Value *value;
    size_t next;
} RenderFrame;

static bool composite(const Value *v)
{
    return v->kind == V_ARRAY || v->kind == V_SET || v->kind == V_MAP ||
           v->kind == V_RECORD || v->kind == V_VARIANT;
}

bool render(Buffer *b, const Value *v, bool display)
{
    RenderFrame local[32], *frames = local;
    size_t depth = 0, capacity = sizeof(local) / sizeof(*local);
    bool ok = true;
    for (;;) {
        const VMSchemaRecord *record = NULL;
        VMSchemaHandle *type = value_schema(v);
        if (v->kind == V_RECORD && type && vm_schema_handle_kind(type) == SCHEMA_NOMINAL)
            record = vm_schema_record(vm_schema_handle_owner(type), vm_schema_handle_target(type));
        if (record && record->opaque) {
            ok = buffer_text(b, record->name) && buffer_text(b, "(<opaque>)");
            if (!ok) break;
        } else if (composite(v)) {
            if (depth == capacity) {
                if (capacity > SIZE_MAX / 2 / sizeof(*frames)) { ok = false; break; }
                size_t grown = capacity * 2;
                RenderFrame *next = malloc(grown * sizeof(*next));
                if (!next) { ok = false; break; }
                memcpy(next, frames, depth * sizeof(*next));
                if (frames != local) free(frames);
                frames = next;
                capacity = grown;
            }
            switch (v->kind) {
            case V_ARRAY: ok = buffer_text(b, "["); break;
            case V_SET: ok = buffer_text(b, "set{"); break;
            case V_MAP: ok = buffer_text(b, "{"); break;
            default:
                ok = buffer_text(b, v->as.named.name) && buffer_text(b, "(");
                break;
            }
            if (!ok) break;
            frames[depth++] = (RenderFrame){v, 0};
        } else if (!render_scalar(b, v, display)) {
            ok = false;
            break;
        }
        bool found = false;
        while (depth && ok) {
            RenderFrame *frame = &frames[depth - 1];
            const Value *parent = frame->value;
            bool named = parent->kind == V_RECORD || parent->kind == V_VARIANT;
            size_t count = named ? parent->as.named.count : parent->as.sequence.count;
            size_t i = frame->next++;
            if (i == count) {
                const char *end = named ? ")" : parent->kind == V_ARRAY ? "]" : "}";
                ok = buffer_text(b, end);
                depth--;
                continue;
            }
            if (i) ok = buffer_text(b, parent->kind == V_MAP && i % 2 ? ": " : ", ");
            if (ok && parent->kind == V_RECORD)
                ok = buffer_text(b, parent->as.named.names[i]) && buffer_text(b, ": ");
            if (!ok) break;
            v = named ? parent->as.named.values[i] : parent->as.sequence.items[i];
            display = true;
            found = true;
            break;
        }
        if (!ok || !found) break;
    }
    if (frames != local) free(frames);
    return ok;
}
