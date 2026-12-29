#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "numeric.h"
#include "tcp_server.h"
#include "verify.h"

#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "tcp_server_observer.h"

VMCoverageRun *coverage_server_begin(Program *program);
void coverage_server_end(VMCoverageRun *run);
static VMCoverageRun *coverage_run;

static char *parameters[] = {"request"};
static char *stream_parameters[] = {"max_bytes"};
static Instruction echo_code[] = {
    {.op = OP_LOAD, .name = "request"},
    {.op = OP_MAKE_VARIANT, .name = "Result", .name2 = "Ok", .count = 1},
    {.op = OP_RETURN}};
static Instruction main_code[] = {{.op = OP_CALL, .name = "$unit", .arity = 0}, {.op = OP_RETURN}};
static Instruction stream_code[] = {{.op = OP_LOAD, .name = "max_bytes"},
                                    {.op = OP_AWAIT_CALL,
                                     .name = "$tcp_server_read_chunk",
                                     .arity = 1},
                                    {.op = OP_RETURN}};
static Instruction ready_code[] = {
    {.op = OP_CALL, .name = "$unit", .arity = 0},
    {.op = OP_MAKE_VARIANT, .name = "Result", .name2 = "Ok", .count = 1},
    {.op = OP_RETURN}};
static Function functions[] = {{.name = "main", .pure = true, .ins = main_code, .ins_count = 2},
                               {.name = "reply",
                                .is_async = true,
                                .param_count = 1,
                                .params = parameters,
                                .ins = echo_code,
                                .ins_count = 3},
                               {.name = "stream_reply",
                                .is_async = true,
                                .param_count = 1,
                                .params = stream_parameters,
                                .ins = stream_code,
                                .ins_count = 3},
                               {.name = "zz_ready",
                                .is_async = true,
                                .param_count = 1,
                                .params = parameters,
                                .ins = ready_code,
                                .ins_count = 3}};
#define echo_function functions[1]
static Program program = {.functions = functions, .count = 4};
static VMTcpServerLimits limits = {4, 2, 32768, 32768, 2000, 2000, 1000};

static bool require_zero_grace_snapshot;

void tcp_test_before_poll(struct pollfd *fds, size_t count)
{
    if (!require_zero_grace_snapshot) return;
    /* connect() can return before the listener's readiness is visible. Wait for
     * the scenario's actual preconditions without consuming either event or
     * letting a writable client complete before final admission. */
    assert(count == 2 && fds[0].events == POLLIN && fds[1].events == POLLOUT);
    for (size_t i = 0; i < count; i++) {
        struct pollfd ready = fds[i];
        int result;
        do { result = poll(&ready, 1, 1000); } while (result < 0 && errno == EINTR);
        assert(result == 1 && (ready.revents & ready.events));
        assert(!(ready.revents & (POLLERR | POLLHUP | POLLNVAL)));
    }
    require_zero_grace_snapshot = false;
}

static size_t unused_port(void)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);
    struct sockaddr_in address = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    assert(!bind(fd, (struct sockaddr *)&address, sizeof(address)));
    socklen_t size = sizeof(address);
    assert(!getsockname(fd, (struct sockaddr *)&address, &size));
    close(fd);
    return ntohs(address.sin_port);
}

static VMTcpServer *start(size_t port, VMTcpServerLimits options)
{
    VM vm = {.program = &program, .coverage_run = coverage_run,
             .coverage = vm_coverage_run_collector(coverage_run)};
    Value *address = value_data(V_STR, (const uint8_t *)"127.0.0.1", 9);
    VMTcpServer *server = tcp_server_start(&vm, (VMCallable){&echo_function, NULL}, address, port, options, true);
    release(address);
    assert(server && !tcp_server_error(server) && !tcp_server_done(server));
    return server;
}

static VMTcpServer *start_stream(size_t port, VMTcpServerLimits options, Value *context)
{
    VM vm = {.program = &program, .coverage_run = coverage_run,
             .coverage = vm_coverage_run_collector(coverage_run)};
    Value *address = value_data(V_STR, (const uint8_t *)"127.0.0.1", 9);
    VMTcpServer *server = tcp_server_start_stream(&vm, (VMCallable){&functions[2], NULL}, context, address, port,
                                                  options, true);
    release(address);
    assert(server && !tcp_server_error(server) && !tcp_server_done(server));
    return server;
}

static int connect_client(size_t port)
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);
    struct sockaddr_in address = {.sin_family = AF_INET,
                                  .sin_addr.s_addr = htonl(INADDR_LOOPBACK),
                                  .sin_port = htons((uint16_t)port)};
    assert(!connect(fd, (struct sockaddr *)&address, sizeof(address)));
    assert(!fcntl(fd, F_SETFL, O_NONBLOCK));
    return fd;
}

static void pump(VMTcpServer *server)
{
    tcp_server_poll(server, 0);
    tcp_server_advance(server, 64);
}

static void drain(VMTcpServer *server)
{
    for (size_t i = 0; i < 4000 && !tcp_server_done(server); i++) {
        tcp_server_poll(server, 1);
        tcp_server_advance(server, 64);
    }
    assert(tcp_server_done(server));
}

static void reply_is(VMTcpServer *server, int fd, const uint8_t *expected, size_t size)
{
    uint8_t buffer[32768];
    size_t received = 0;
    bool eof = false;
    for (size_t i = 0; i < 4000 && !eof; i++) {
        tcp_server_poll(server, 1);
        tcp_server_advance(server, 64);
        ssize_t n = recv(fd, buffer + received, sizeof(buffer) - received, 0);
        if (n > 0) {
            received += (size_t)n;
        } else if (!n) {
            eof = true;
        } else {
            assert(errno == EAGAIN || errno == EWOULDBLOCK);
        }
    }
    if (!eof || received != size || memcmp(buffer, expected, size)) {
        fprintf(stderr, "TCP reply mismatch: eof=%d received=%zu expected=%zu trap=%s\n",
                eof, received, size, tcp_server_error(server) ? tcp_server_error(server) : "none");
    }
    assert(eof && received == size && !memcmp(buffer, expected, size));
}

static Value *outcomes(VMTcpServer *server, size_t count)
{
    assert(!tcp_server_error(server));
    Value *result = tcp_server_result(server);
    assert(result && !strcmp(result->as.named.name, "Ok"));
    Value *array = result->as.named.values[0];
    assert(array->kind == V_ARRAY && array->as.sequence.count == count);
    return array;
}

static void outbound_contracts(void)
{
    int backend = socket(AF_INET, SOCK_STREAM, 0);
    assert(backend >= 0);
    struct sockaddr_in address = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    assert(!bind(backend, (struct sockaddr *)&address, sizeof(address)) && !listen(backend, 2));
    socklen_t length = sizeof(address);
    assert(!getsockname(backend, (struct sockaddr *)&address, &length));
    assert(!fcntl(backend, F_SETFL, O_NONBLOCK));
    Instruction code[] = {
        {.op = OP_CONST, .constant = {.tag = 3, .text = "127.0.0.1", .text_length = 9}},
        {.op = OP_CONST},
        {.op = OP_LOAD, .name = "request"},
        {.op = OP_CONST},
        {.op = OP_CONST},
        {.op = OP_AWAIT_CALL, .name = "$tcp_exchange", .arity = 5},
        {.op = OP_RETURN}};
    assert(pn_big_from_u64(&code[1].constant.number, ntohs(address.sin_port)));
    assert(pn_big_from_u64(&code[3].constant.number, 32));
    assert(pn_big_from_u64(&code[4].constant.number, 2000));
    echo_function.ins = code;
    echo_function.ins_count = 7;
    /* Replacing a verified body requires rebuilding its derived execution links. */
    const char *verification_error = NULL;
    assert(verify(&program, &verification_error));
    size_t port = unused_port();
    VMTcpServerLimits options = limits;
    options.drain_ms = 0;
    VMTcpServer *server = start(port, options);
    int fronts[2], peers[2];
    for (size_t i = 0; i < 2; i++) {
        fronts[i] = connect_client(port);
        assert(send(fronts[i], "x", 1, 0) == 1 && !shutdown(fronts[i], SHUT_WR));
        peers[i] = -1;
        for (size_t n = 0; n < 4000 && peers[i] < 0; n++) {
            tcp_server_poll(server, 1);
            tcp_server_advance(server, 64);
            peers[i] = accept(backend, NULL, NULL);
            if (peers[i] < 0) {
                assert(errno == EAGAIN || errno == EWOULDBLOCK);
            }
        }
        assert(peers[i] >= 0);
    }
    assert(!fcntl(peers[1], F_SETFL, O_NONBLOCK));
    bool request_eof = false;
    for (size_t i = 0; i < 4000 && !request_eof; i++) {
        tcp_server_poll(server, 1);
        tcp_server_advance(server, 64);
        char received[8];
        ssize_t n = read(peers[1], received, sizeof(received));
        if (!n) {
            request_eof = true;
        } else if (n < 0) {
            assert(errno == EAGAIN || errno == EWOULDBLOCK);
        } else {
            assert(n == 1 && received[0] == 'x');
        }
    }
    assert(request_eof);
    assert(write(peers[1], "x", 1) == 1);
    close(peers[1]);
    reply_is(server, fronts[1], (const uint8_t *)"x", 1);
    /* Stop cancels the other handler's real outbound wait immediately. */
    tcp_server_stop(server);
    assert(tcp_server_done(server));
    Value *reports = outcomes(server, 2);
    assert(!strcmp(reports->as.sequence.items[0]->as.named.name, "Error"));
    assert(!strcmp(reports->as.sequence.items[1]->as.named.name, "Ok"));
    tcp_server_destroy(server);
    char buffer[8];
    struct pollfd ready = {.fd = peers[0], .events = POLLIN};
    assert(poll(&ready, 1, 2000) == 1);
    /* The request may have been sent before cancellation. Its write half has
     * closed either way, and destroying the owner cannot resume its child. */
    ssize_t n = read(peers[0], buffer, sizeof(buffer));
    assert(n == 0 || n == 1);
    if (n == 1) {
        assert(read(peers[0], buffer, sizeof(buffer)) == 0);
    }
    close(peers[0]);
    close(fronts[0]);
    close(fronts[1]);
    close(backend);
    pn_big_free(&code[1].constant.number);
    pn_big_free(&code[3].constant.number);
    pn_big_free(&code[4].constant.number);
    echo_function.ins = echo_code;
    echo_function.ins_count = 3;
}

static void zero_grace_contract(void)
{
    VMTcpServerLimits options = limits;
    options.clients = options.concurrency = 2;
    options.drain_ms = 0;
    size_t port = unused_port();
    VMTcpServer *server = start(port, options);
    int first = connect_client(port);
    tcp_server_poll(server, 1000); /* wait for acceptance, not a zero-time guess */
    assert(!shutdown(first, SHUT_WR));
    tcp_server_poll(server, 1000);  /* wait for EOF before running the handler */
    tcp_server_advance(server, 64); /* response waiting for write readiness */
    int last = connect_client(port);
    require_zero_grace_snapshot = true;
    tcp_server_poll(server, 0); /* accept and POLLOUT in the same snapshot */
    assert(!require_zero_grace_snapshot);
    assert(tcp_server_done(server));
    Value *reports = outcomes(server, 2);
    for (size_t i = 0; i < 2; i++) {
        assert(!strcmp(reports->as.sequence.items[i]->as.named.name, "Error"));
    }
    tcp_server_destroy(server);
    close(first);
    close(last);
}

void tcp_zero_grace_contracts(void)
{
    const char *error = NULL;
    assert(verify(&program, &error));
    for (size_t i = 0; i < 20; i++) zero_grace_contract();
}

static void embedded_contracts(void)
{
    char *params[] = {"address", "port", "handler", "limits"};
    Instruction code[] = {{.op = OP_LOAD, .name = "address"},
                          {.op = OP_LOAD, .name = "port"},
                          {.op = OP_LOAD, .name = "handler"},
                          {.op = OP_LOAD, .name = "limits"},
                          {.op = OP_AWAIT_CALL, .name = "$tcp_serve", .arity = 4},
                          {.op = OP_RETURN}};
    Function all[] = {functions[0],
                      functions[1],
                      {.name = "serve",
                       .is_async = true,
                       .param_count = 4,
                       .params = params,
                       .ins = code,
                       .ins_count = 6}};
    Program complete = {.functions = all, .count = 3};
    const char *error;
    assert(verify(&complete, &error));
    char *fields[] = {"clients",        "concurrency",       "request_limit",
                      "response_limit", "client_timeout_ms", "admission_timeout_ms",
                      "drain_ms"};
    Value *values[] = {value_size(2),   value_size(2),   value_size(8), value_size(8),
                       value_size(100), value_size(100), value_size(0)};
    Value *args[] = {value_data(V_STR, (const uint8_t *)"127.0.0.1", 9), value_size(unused_port()),
                     value_data(V_STR, (const uint8_t *)"reply", 5),
                     named_value(V_RECORD, "TcpServerLimits", fields, values, 7)};
    for (size_t i = 0; i < 7; i++) {
        release(values[i]);
    }
    for (size_t mode = 0; mode < 7; mode++) {
        VM vm = {.program = &complete};
        VMExecution *execution = vm_execution_create(&vm, &all[2], args, NULL, NULL, &error);
        assert(execution && !error);
        if (mode == 1 || mode == 3) {
            assert(vm_execution_enable_tcp(execution));
        }
        if (mode >= 2) {
            assert(vm_execution_enable_server(execution));
        }
        if (mode == 6) {
            args[3]->as.named.names[0][0] = 'X';
        }
        if (mode == 3) {
            args[3]->as.named.values[0]->kind = V_BOOL;
        }
        if (mode == 4) {
            args[2]->as.bytes.data[0] = 0;
        }
        if (mode == 5) {
            all[1].is_async = false; /* forged callable target */
        }
        VMExecutionStatus status = vm_execution_advance(execution, 100);
        if (mode < 2 || mode == 3 || mode == 6) {
            assert(status == VM_TRAPPED);
        } else {
            assert(status == VM_WAITING);
            assert(!vm_execution_complete_read(execution, NULL));
            assert(!vm_execution_complete_print(execution, NULL));
            assert(vm_execution_stop_server(execution));
            assert(vm_execution_pump_server(execution, 64, 0));
            status = vm_execution_advance(execution, 100);
            assert(status == (mode == 2 ? VM_COMPLETED : VM_TRAPPED));
        }
        args[3]->as.named.values[0]->kind = V_NAT;
        args[2]->as.bytes.data[0] = 'r';
        args[3]->as.named.names[0][0] = 'c';
        all[1].is_async = true;
        assert(vm_execution_destroy(execution));
    }
    for (size_t i = 0; i < 4; i++) {
        release(args[i]);
    }
    code[4].op = OP_CALL;
    assert(!verify(&complete, &error));
    code[4].op = OP_AWAIT_CALL;
    code[4].arity = 3;
    assert(!verify(&complete, &error));
}

static void streaming_contracts(void)
{
    size_t port = unused_port();
    VMTcpServerLimits options = {1, 1, 256, 256, 2000, 2000, 1000};
    Value *context = value_size(64);
    VMTcpServer *server = start_stream(port, options, context);
    release(context);
    int fd = connect_client(port);
    static const uint8_t request[] = "GET /alpha HTTP/1.1\r\n";
    assert(send(fd, request, sizeof(request) - 1, 0) == (ssize_t)(sizeof(request) - 1));
    /* The peer keeps its write side open until it receives the response. */
    reply_is(server, fd, request, sizeof(request) - 1);
    drain(server);
    Value *reports = outcomes(server, 1);
    assert(!strcmp(reports->as.sequence.items[0]->as.named.name, "Ok"));
    tcp_server_destroy(server);
    close(fd);

    options.request_limit = 4;
    port = unused_port();
    context = value_size(64);
    server = start_stream(port, options, context);
    release(context);
    fd = connect_client(port);
    assert(send(fd, request, sizeof(request) - 1, 0) == (ssize_t)(sizeof(request) - 1));
    drain(server);
    reports = outcomes(server, 1);
    Value *failure = reports->as.sequence.items[0];
    assert(!strcmp(failure->as.named.name, "Error"));
    assert(failure->as.named.values[0]->as.bytes.length == strlen("TCP request limit exceeded"));
    assert(!memcmp(failure->as.named.values[0]->as.bytes.data, "TCP request limit exceeded",
                   strlen("TCP request limit exceeded")));
    struct pollfd ready = {.fd = fd, .events = POLLIN};
    assert(poll(&ready, 1, 1000) == 1);
    assert(recv(fd, (uint8_t[1]){0}, 1, 0) == 0);
    tcp_server_destroy(server);
    close(fd);

    for (size_t invalid_limit = 0; invalid_limit < 2; invalid_limit++) {
        port = unused_port();
        context = value_size(invalid_limit ? 16385 : 0);
        server = start_stream(port, options, context);
        release(context);
        fd = connect_client(port);
        /* A connected peer need not be ready at the first nonblocking poll. */
        drain(server);
        assert(tcp_server_error(server));
        tcp_server_destroy(server);
        close(fd);
    }
}

static bool register_without_effect(void *context, Value *value, const char **error)
{
    (void)context;
    (void)value;
    (void)error;
    return true;
}

static void server_read_scope_contract(void)
{
    VM vm = {.program = &program};
    Value *limit = value_size(64);
    Value *arguments[] = {limit};
    const char *error = NULL;
    VMExecution *execution = vm_execution_create_async(&vm, &functions[2], arguments,
                                                       register_without_effect, NULL, &error);
    assert(execution && !error);
    assert(vm_execution_advance(execution, 8) == VM_TRAPPED);
    assert(strstr(vm.error, "unavailable in this execution"));
    assert(vm_execution_destroy(execution));
    release(limit);
}

static void continuous_contracts(void)
{
    VM vm = {.program = &program};
    Value *address = value_data(V_STR, (const uint8_t *)"127.0.0.1", 9);
    Value *context = value_size(4);
    VMTcpServiceLimits options = {2, 4096, 4096, 2000, 0};
    size_t port = unused_port();
    VMTcpServer *server =
        tcp_server_start_service(&vm, (VMCallable){&functions[2], NULL}, context, address, port, options, false);
    assert(server && !tcp_server_done(server));
    assert(tcp_server_set_ready_handler(server, (VMCallable){&functions[3], NULL}, context, false));
    for (size_t i = 0; i < 300; i++) {
        int fd = connect_client(port);
        assert(send(fd, "ok", 2, 0) == 2);
        reply_is(server, fd, (const uint8_t *)"ok", 2);
        close(fd);
        assert(!tcp_server_done(server));
    }
    int waiting = connect_client(port);
    pump(server);
    tcp_server_stop(server);
    assert(tcp_server_done(server) && !tcp_server_error(server));
    Value *result = tcp_server_result(server);
    assert(result && !strcmp(result->as.named.name, "Ok"));
    Value *summary = result->as.named.values[0];
    assert(!strcmp(summary->as.named.name, "TcpServiceSummary"));
    size_t accepted, succeeded, failed;
    assert(value_index(summary->as.named.values[0], &accepted) && accepted == 301);
    assert(value_index(summary->as.named.values[1], &succeeded) && succeeded == 300);
    assert(value_index(summary->as.named.values[2], &failed) && failed == 1);
    close(waiting);
    tcp_server_destroy(server);
    // A readiness callback cannot postpone an explicit stop indefinitely.
    Instruction endless[] = {{.op = OP_JUMP, .target = 0}, {.op = OP_RETURN}};
    functions[3].ins = endless;
    functions[3].ins_count = 2;
    server = tcp_server_start_service(&vm, (VMCallable){&functions[2], NULL}, context, address, unused_port(), options,
                                      false);
    assert(tcp_server_set_ready_handler(server, (VMCallable){&functions[3], NULL}, context, false));
    pump(server);
    assert(!tcp_server_done(server));
    tcp_server_stop(server);
    assert(tcp_server_done(server) && !tcp_server_error(server));
    summary = tcp_server_result(server)->as.named.values[0];
    assert(value_index(summary->as.named.values[0], &accepted) && accepted == 0);
    tcp_server_destroy(server);
    functions[3].ins = ready_code;
    functions[3].ins_count = 3;
    release(context);
    release(address);
}

static void retained_callback_contracts(void)
{
    char *params[] = {"capture", "request"};
    Instruction reply[] = {{.op = OP_LOAD, .name = "capture"},
        {.op = OP_MAKE_VARIANT, .name = "Result", .name2 = "Ok", .count = 1}, {.op = OP_RETURN}};
    Instruction ready[] = {{.op = OP_LOAD, .name = "capture"}, {.op = OP_POP},
        {.op = OP_CALL, .name = "$unit"},
        {.op = OP_MAKE_VARIANT, .name = "Result", .name2 = "Ok", .count = 1}, {.op = OP_RETURN}};
    Function local_functions[] = {
        {.name = "main", .ins = main_code, .ins_count = 2},
        {.name = "reply", .params = params, .param_count = 2, .is_async = true,
         .ins = reply, .ins_count = 3},
        {.name = "ready", .params = params, .param_count = 2, .is_async = true,
         .ins = ready, .ins_count = 5}};
    /* Canonical names: main, ready, reply. */
    Function swap = local_functions[1]; local_functions[1] = local_functions[2]; local_functions[2] = swap;
    Program local_program = {.functions = local_functions, .count = 3};
    const char *error = NULL;
    assert(verify(&local_program, &error));
    Value *payload = value_data(V_BYTES, (const uint8_t *)"retained", 8);
    Value *marker = value_size(17);
    Value *address = value_data(V_STR, (const uint8_t *)"127.0.0.1", 9);
    for (size_t mode = 0; mode < 3; mode++) {
        CaptureCheck status;
        Value *callback = value_closure("reply", &payload, 1, &status);
        Value *readiness = value_closure("ready", &marker, 1, &status);
        VM vm = {.program = &local_program};
        VMCallable worker = vm_resolve_callable(&vm, callback, 1);
        VMCallable ready_callback = vm_resolve_callable(&vm, readiness, 1);
        assert(worker.function && ready_callback.function);
        assert(!vm_resolve_callable(&vm, callback, 2).function);
        assert(!vm_callable_valid(&vm, (VMCallable){ready_callback.function, callback}, 1));
        size_t port = unused_port();
        VMTcpServerLimits finite = {2, 2, 4096, 4096, 2000, 2000, 1000};
        VMTcpServiceLimits continuous = {2, 4096, 4096, 2000, 0};
        VMTcpServer *server = mode == 0 ? tcp_server_start(&vm, worker, address, port, finite, false)
            : mode == 1 ? tcp_server_start_stream(&vm, worker, value_unit(), address, port, finite, false)
            : tcp_server_start_service(&vm, worker, value_unit(), address, port, continuous, false);
        assert(server && !tcp_server_done(server));
        if (mode == 2) assert(tcp_server_set_ready_handler(server, ready_callback, value_unit(), false));
        release(callback);
        release(readiness);
        assert(payload->refs == 2 && marker->refs == (mode == 2 ? 2u : 1u));
        for (size_t i = 0; i < 2; i++) {
            int fd = connect_client(port);
            assert(!shutdown(fd, SHUT_WR));
            reply_is(server, fd, (const uint8_t *)"retained", 8);
            close(fd);
        }
        if (mode == 2) tcp_server_stop(server);
        else drain(server);
        assert(!tcp_server_error(server));
        tcp_server_destroy(server);
        assert(payload->refs == 1 && marker->refs == 1);
    }
    release(payload); release(marker); release(address);
}

void tcp_server_contracts(void)
{
    retained_callback_contracts();
    const char *error;
    assert(verify(&program, &error));
    coverage_run = coverage_server_begin(&program);
    size_t port = unused_port();
    VMTcpServer *server = start(port, limits);
    int slow = connect_client(port);
    pump(server);
    int fast = connect_client(port);
    const uint8_t request[] = {'h', 0, 'i'};
    assert(send(fast, request, sizeof(request), 0) == (ssize_t)sizeof(request));
    assert(!shutdown(fast, SHUT_WR));
    reply_is(server, fast, request, sizeof(request));
    assert(!tcp_server_done(server)); /* stalled reader did not block fast */
    close(fast);
    /* Reuse the completed slot while the first connection still waits. */
    int next = connect_client(port);
    assert(!shutdown(next, SHUT_WR));
    reply_is(server, next, request, 0);
    close(next);
    tcp_server_stop(server);
    assert(!shutdown(slow, SHUT_WR));
    reply_is(server, slow, request, 0);
    close(slow);
    drain(server);
    Value *reports = outcomes(server, 3);
    for (size_t i = 0; i < 3; i++) {
        assert(!strcmp(reports->as.sequence.items[i]->as.named.name, "Ok"));
    }
    tcp_server_destroy(server);
    coverage_server_end(coverage_run);
    coverage_run = NULL;

    /* Request overflow, response overflow, zero-length limits and client expiry. */
    for (size_t mode = 0; mode < 4; mode++) {
        VMTcpServerLimits options = limits;
        options.clients = options.concurrency = 1;
        if (mode == 0 || mode == 2) {
            options.request_limit = 0;
        }
        if (mode == 1 || mode == 2) {
            options.response_limit = 0;
        }
        if (mode == 3) {
            options.client_timeout_ms = 1;
        }
        port = unused_port();
        server = start(port, options);
        int client = connect_client(port);
        if (mode < 2) {
            assert(send(client, request, sizeof(request), 0) == (ssize_t)sizeof(request));
        }
        if (mode < 3) {
            assert(!shutdown(client, SHUT_WR));
        }
        drain(server);
        reports = outcomes(server, 1);
        assert(!strcmp(reports->as.sequence.items[0]->as.named.name, mode == 2 ? "Ok" : "Error"));
        close(client);
        tcp_server_destroy(server);
    }

    /* Grace expiry and immediate destruction release pending descriptors. */
    for (size_t mode = 0; mode < 4; mode++) {
        VMTcpServerLimits options = limits;
        options.drain_ms = 0;
        port = unused_port();
        server = start(port, options);
        int client = connect_client(port);
        /* Admission must precede stop/destruction. A zero-wait poll can run
         * before the loopback listener reports the completed connection. */
        tcp_server_poll(server, 1000);
        tcp_server_advance(server, 64);
        if (mode == 1) {
            assert(!shutdown(client, SHUT_WR));
            tcp_server_poll(server, 0);
        }
        if (mode == 3) {
            tcp_server_advance(server, 64); /* response awaiting write */
        }
        if (mode == 2 || mode == 3) {
            tcp_server_stop(server);
            assert(tcp_server_done(server));
            reports = outcomes(server, 1);
            assert(!strcmp(reports->as.sequence.items[0]->as.named.name, "Error"));
        }
        tcp_server_destroy(server);
        struct pollfd ready = {.fd = client, .events = POLLIN};
        assert(poll(&ready, 1, 2000) == 1);
        uint8_t byte;
        assert(recv(client, &byte, 1, 0) == 0);
        close(client);
    }

    /* No admission, and conflicting listener errors. */
    VMTcpServerLimits options = limits;
    options.admission_timeout_ms = 1;
    server = start(unused_port(), options);
    drain(server);
    outcomes(server, 0);
    tcp_server_destroy(server);
    port = unused_port();
    server = start(port, limits);
    VM vm = {.program = &program};
    Value *address = value_data(V_STR, (const uint8_t *)"127.0.0.1", 9);
    VMTcpServer *conflict = tcp_server_start(&vm, (VMCallable){&echo_function, NULL}, address, port, limits, true);
    assert(tcp_server_done(conflict) && !tcp_server_error(conflict));
    assert(!strcmp(tcp_server_result(conflict)->as.named.name, "Error"));
    tcp_server_destroy(conflict);
    tcp_server_destroy(server);
    Function foreign = echo_function;
    server = tcp_server_start(&vm, (VMCallable){&foreign, NULL}, address, port, limits, true);
    assert(tcp_server_done(server) && tcp_server_error(server));
    tcp_server_destroy(server);
    release(address);

    /* Handler traps and malformed results fail the owner; budgeted endless
     * computation remains cancellable at its real client deadline. */
    Instruction invalid[] = {{.op = OP_CONST, .constant = {.tag = 4}}, {.op = OP_RETURN}};
    Instruction trapped[] = {{.op = OP_MATCH_FAIL}, {.op = OP_RETURN}};
    Instruction endless[] = {{.op = OP_JUMP, .target = 0}, {.op = OP_RETURN}};
    Instruction *saved = echo_function.ins;
    for (size_t mode = 0; mode < 3; mode++) {
        echo_function.ins = mode == 0 ? invalid : mode == 1 ? trapped : endless;
        echo_function.ins_count = 2;
        assert(verify(&program, &error));
        options = limits;
        options.clients = options.concurrency = 1;
        options.client_timeout_ms = 5;
        port = unused_port();
        server = start(port, options);
        int client = connect_client(port);
        assert(!shutdown(client, SHUT_WR));
        drain(server);
        if (mode < 2) {
            assert(tcp_server_error(server));
        } else {
            outcomes(server, 1);
        }
        tcp_server_destroy(server);
        close(client);
    }
    echo_function.ins = saved;
    echo_function.ins_count = 3;
    outbound_contracts();
    embedded_contracts();
    zero_grace_contract();
    streaming_contracts();
    server_read_scope_contract();
    continuous_contracts();
}
