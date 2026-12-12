/* Real synchronous file effects composed with the saved application protocol.
 * Include after the owner helpers; this is a test adapter, not a public API. */
#include <errno.h>
#include <unistd.h>

enum { FILE_SINK_PATHS = APP_ITEMS + 1 };
typedef enum { FILE_NORMAL, FILE_LOST_CONFIRMATION, FILE_CORRUPT_READBACK } FileFault;
enum {
    FILE_CASE_SUCCESS, FILE_CASE_PRESSURE, FILE_CASE_ITEM_CONFLICT, FILE_CASE_FINAL_CONFLICT,
    FILE_CASE_CANCEL_BEFORE, FILE_CASE_CANCEL_AFTER_WRITE, FILE_CASE_CANCEL_AFTER_ACK,
    FILE_CASE_LATE, FILE_CASE_LOST, FILE_CASE_CORRUPT, FILE_CASE_COUNT
};
typedef struct {
    char directory[80], paths[FILE_SINK_PATHS][128];
    bool owned[FILE_SINK_PATHS], sentinel[FILE_SINK_PATHS];
    bool active, quiescent;
    size_t attempts[FILE_SINK_PATHS], writes[FILE_SINK_PATHS], verified[FILE_SINK_PATHS];
    size_t opened, closed;
} ApplicationFileSink;

static const char file_completion[] = "1:a\n2:b c\n";
static const char file_sentinel[] = "preserve existing file";

static void application_file_setup(ApplicationFileSink *sink)
{
    memset(sink, 0, sizeof(*sink));
    strcpy(sink->directory, "worker-files-XXXXXX");
    assert(mkdtemp(sink->directory));
    const char *names[] = {"item-1", "item-2", "complete"};
    for (size_t i = 0; i < FILE_SINK_PATHS; i++) {
        int n = snprintf(sink->paths[i], sizeof(sink->paths[i]), "%s/%s", sink->directory, names[i]);
        assert(n > 0 && (size_t)n < sizeof(sink->paths[i]));
    }
}

static void application_file_close(ApplicationFileSink *sink, FILE *file)
{
    /* A real close failure does not prove quiescence. Fail this bounded fixture
     * rather than retrying close or pretending the descriptor is settled. */
    assert(fclose(file) == 0);
    sink->closed++;
}

static bool application_file_read(const char *path, const uint8_t *expected, size_t length,
                                   ApplicationFileSink *account)
{
    assert(length < 64 && (!account || !account->quiescent));
    FILE *file = fopen(path, "rb");
    if (!file) return false;
    if (account) account->opened++;
    uint8_t bytes[64];
    size_t count = fread(bytes, 1, sizeof(bytes), file);
    bool same = !ferror(file) && feof(file) && count == length && !memcmp(bytes, expected, length);
    if (account) application_file_close(account, file);
    else assert(fclose(file) == 0); /* Independent post-teardown inspection. */
    return same;
}

static SinkState application_file_store(ApplicationFileSink *sink, size_t index,
                                         const uint8_t *bytes, size_t length, FileFault fault)
{
    assert(!sink->active && !sink->quiescent && index < FILE_SINK_PATHS && length < 64);
    assert(sink->attempts[index]++ == 0 && !sink->owned[index]);
    sink->active = true;
    FILE *file = fopen(sink->paths[index], "wx");
    if (!file) {
        /* Conflict cases must exercise exclusive creation, not an incidental
         * permission, missing directory or resource failure. */
        assert(errno == EEXIST);
        sink->active = false;
        return SINK_REJECTED;
    }
    sink->opened++;
    sink->owned[index] = true;
    uint8_t altered[64];
    memcpy(altered, bytes, length);
    if (fault == FILE_CORRUPT_READBACK) { assert(length); altered[0] ^= 1; }
    size_t count = fwrite(altered, 1, length, file);
    bool written = count == length && !ferror(file);
    application_file_close(sink, file);
    sink->writes[index]++;
    SinkState outcome = SINK_UNKNOWN;
    if (written && fault != FILE_LOST_CONFIRMATION && application_file_read(sink->paths[index], bytes, length, sink)) {
        sink->verified[index]++;
        outcome = SINK_COMMITTED;
    }
    sink->active = false;
    return outcome;
}

static void application_file_conflict(ApplicationFileSink *sink, size_t index)
{
    FILE *file = fopen(sink->paths[index], "wx");
    assert(file && fwrite(file_sentinel, 1, strlen(file_sentinel), file) == strlen(file_sentinel));
    assert(fclose(file) == 0);
    sink->sentinel[index] = true; /* Fixture-owned, never adapter-owned. */
}

static bool application_file_item(ApplicationOwner *owner, ApplicationFileSink *sink,
                                   FileFault fault, bool late)
{
    if (sink->quiescent || !application_sink_begin(owner)) return false;
    assert(!application_quiesce(owner) && !application_destroy(owner));
    Value *value = NULL;
    assert(vm_worker_service_value(owner->service, OUTPUT_QUEUE, owner->held_output, &value));
    size_t item = application_output_id(value);
    Value *body = value->as.named.values[2];
    SinkState outcome = application_file_store(sink, item - 1, body->as.bytes.data, body->as.bytes.length, fault);
    if (late) {
        /* Deterministic clock injection at synchronous return, not a measured
         * slow filesystem or asynchronous cancellation claim. */
        owner->now = APP_DEADLINE;
        application_expire(owner);
        owner->failed = true;
    }
    /* The existing memory oracle records the observed disposition. Disk effects
     * and actual stream ownership are checked independently below. */
    application_sink_complete(owner, outcome);
    return true;
}

static bool application_file_finalise(ApplicationOwner *owner, ApplicationFileSink *sink)
{
    if (sink->quiescent || owner->failed || owner->now >= APP_DEADLINE) return false;
    for (size_t i = 0; i < APP_ITEMS; i++)
        if (owner->items[i].sink != SINK_COMMITTED || !owner->items[i].ack_observed) return false;
    application_trace(owner, EVENT_FINALISE_ATTEMPT, 0);
    SinkState outcome = application_file_store(sink, APP_ITEMS, (const uint8_t *)file_completion,
                                               strlen(file_completion), FILE_NORMAL);
    if (outcome != SINK_COMMITTED) { owner->failed = true; return false; }
    application_trace(owner, EVENT_FINALISE, 0);
    owner->finalised = true;
    return true;
}

static void application_file_teardown(ApplicationOwner *owner, ApplicationFileSink *sink)
{
    assert(!sink->active && sink->opened == sink->closed);
    sink->quiescent = true; /* No pending calls, callbacks, threads or streams. */
    assert(!application_quiesce(owner) && !application_destroy(owner));
    application_host_barrier(owner);
    assert(application_quiesce(owner) && application_destroy(owner));
    application_check_trace(owner);
    assert(!application_file_item(owner, sink, FILE_NORMAL, false));
    assert(!application_file_finalise(owner, sink));
}

static void application_file_cleanup(ApplicationFileSink *sink, unsigned mode)
{
    /* Inspect actual disk state after service/group destruction. No recursive
     * deletion or removal of a conflicting path is part of adapter cleanup. */
    for (size_t i = 0; i < FILE_SINK_PATHS; i++) {
        assert(sink->writes[i] <= 1 && sink->verified[i] <= sink->writes[i]);
        if (sink->owned[i]) {
            const char *text = i == APP_ITEMS ? file_completion : application_output[i];
            uint8_t expected[64]; size_t length = strlen(text); memcpy(expected, text, length);
            if (mode == FILE_CASE_CORRUPT && i == 0) expected[0] ^= 1;
            assert(application_file_read(sink->paths[i], expected, length, NULL));
            assert(unlink(sink->paths[i]) == 0);
            sink->owned[i] = false;
        }
        if (sink->sentinel[i]) {
            assert(application_file_read(sink->paths[i], (const uint8_t *)file_sentinel, strlen(file_sentinel), NULL));
        } else {
            assert(access(sink->paths[i], F_OK) == -1 && errno == ENOENT);
        }
    }
    assert(sink->opened == sink->closed && sink->quiescent && !sink->active);
    /* Only the test fixture, after verifying preservation, removes its sentinels. */
    for (size_t i = 0; i < FILE_SINK_PATHS; i++)
        if (sink->sentinel[i]) assert(unlink(sink->paths[i]) == 0);
    assert(rmdir(sink->directory) == 0);
}

static void application_file_case(ApplicationProgram *app, unsigned mode)
{
    ApplicationOwner owner;
    ApplicationFileSink sink;
    application_setup(&owner, app);
    application_file_setup(&sink);
    if (mode == FILE_CASE_ITEM_CONFLICT) application_file_conflict(&sink, 0);
    if (mode == FILE_CASE_FINAL_CONFLICT) application_file_conflict(&sink, APP_ITEMS);
    assert(!application_file_finalise(&owner, &sink) && !sink.attempts[APP_ITEMS]);
    application_first_output(&owner);
    if (mode == FILE_CASE_CANCEL_BEFORE) {
        vm_worker_group_stop(owner.groups[0]); owner.failed = true;
        assert(!application_file_item(&owner, &sink, FILE_NORMAL, false));
        assert(!sink.attempts[0] && !sink.writes[0]);
    } else {
        FileFault fault = mode == FILE_CASE_LOST ? FILE_LOST_CONFIRMATION : mode == FILE_CASE_CORRUPT ? FILE_CORRUPT_READBACK : FILE_NORMAL;
        assert(application_file_item(&owner, &sink, fault, mode == FILE_CASE_LATE));
        assert(sink.attempts[0] == 1 && sink.writes[0] == (mode != FILE_CASE_ITEM_CONFLICT));
        assert(owner.items[0].sink == (mode == FILE_CASE_ITEM_CONFLICT ? SINK_REJECTED : (mode == FILE_CASE_LOST || mode == FILE_CASE_CORRUPT) ? SINK_UNKNOWN : SINK_COMMITTED));
        assert(sink.verified[0] == (mode != FILE_CASE_ITEM_CONFLICT && mode < FILE_CASE_LOST));
        assert(!application_file_finalise(&owner, &sink) && !sink.attempts[APP_ITEMS]);
        if (mode == FILE_CASE_SUCCESS || mode == FILE_CASE_PRESSURE || mode == FILE_CASE_FINAL_CONFLICT) {
            if (mode == FILE_CASE_PRESSURE) application_ack_pressure(&owner);
            else {
                application_control_complete(&owner); application_tick(&owner, 3);
                assert(application_ack_offer(&owner, owner.acks[0]));
            }
            application_tick(&owner, 3); application_receive_output(&owner); application_until_ack(&owner, 2);
            assert(owner.items[0].ack_observed && sink.writes[0] == 1);
            assert(application_file_item(&owner, &sink, FILE_NORMAL, false));
            assert(application_ack_offer(&owner, owner.acks[1]));
            application_complete_handler(&owner);
            assert(application_file_finalise(&owner, &sink) == (mode != FILE_CASE_FINAL_CONFLICT));
            assert(sink.writes[1] == 1 && sink.verified[1] == 1);
            assert(sink.attempts[APP_ITEMS] == 1 && sink.writes[APP_ITEMS] == (mode != FILE_CASE_FINAL_CONFLICT));
        } else {
            if (mode == FILE_CASE_CANCEL_AFTER_ACK) {
                application_ack_pressure(&owner);
                assert(owner.sends[ACK_QUEUE] == 1 && !owner.items[0].ack_observed);
            }
            if (mode == FILE_CASE_ITEM_CONFLICT || mode >= FILE_CASE_LATE) assert(!application_ack_offer(&owner, owner.acks[0]));
            if (mode == FILE_CASE_ITEM_CONFLICT) application_negative_ack(&owner, app);
            vm_worker_group_stop(owner.groups[0]); owner.failed = true;
            assert(!application_file_item(&owner, &sink, FILE_NORMAL, false));
            assert(!owner.items[0].ack_observed && !sink.attempts[1] && !sink.attempts[APP_ITEMS]);
            assert(owner.ack_submissions == (mode == FILE_CASE_ITEM_CONFLICT || mode == FILE_CASE_CANCEL_AFTER_ACK));
        }
    }
    application_file_teardown(&owner, &sink);
    application_file_cleanup(&sink, mode);
}

static void application_file_contracts(ApplicationProgram *app)
{
    for (unsigned mode = 0; mode < FILE_CASE_COUNT; mode++) application_file_case(app, mode);
    puts("typed worker file backend: 10 cases passed");
}
