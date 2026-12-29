#ifndef PANACKELTY_TCP_SERVER_TEST_OBSERVER_H
#define PANACKELTY_TCP_SERVER_TEST_OBSERVER_H

/* Native fixture synchronisation only; absent from the shipped VM. */
void tcp_test_before_poll(struct pollfd *fds, size_t count);

#endif
