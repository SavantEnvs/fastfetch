// HTTP responses: the PublicIP and Weather modules talk to a web server through
// ffNetworkingSendHttpRequest + ffNetworkingRecvHttpResponse (status/header parsing,
// Content-Length limit, Transfer-Encoding: chunked decoding). The fuzz input is the server's
// reply: a loopback listener accepts the client's connection, reads its request, sends the input
// and closes, exactly as a hostile server would.
#include "common/networking.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int listenFd = -1;
static uint16_t port;

typedef struct { const uint8_t* data; size_t size; } Reply;

static void* serve(void* arg) {
    Reply* r = arg;
    int c = accept(listenFd, NULL, NULL);
    if (c < 0) return NULL;
    char req[4096];
    size_t got = 0;
    while (got < sizeof(req) - 1) { // read the request head, so the client's send completes
        ssize_t n = recv(c, req + got, sizeof(req) - 1 - got, 0);
        if (n <= 0) break;
        got += (size_t) n;
        req[got] = '\0';
        if (strstr(req, "\r\n\r\n")) break;
    }
    size_t off = 0;
    while (off < r->size) {
        ssize_t n = send(c, r->data + off, r->size - off, MSG_NOSIGNAL);
        if (n <= 0) break; // the client gave up on the response (e.g. too large)
        off += (size_t) n;
    }
    close(c);
    return NULL;
}

int LLVMFuzzerInitialize(int* argc, char*** argv) {
    (void) argc; (void) argv;
    listenFd = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
    if (listenFd < 0 || bind(listenFd, (struct sockaddr*) &a, sizeof(a)) != 0 || listen(listenFd, 16) != 0) abort();
    socklen_t l = sizeof(a);
    getsockname(listenFd, (struct sockaddr*) &a, &l);
    port = ntohs(a.sin_port);
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    Reply r = { data, size };
    pthread_t t;
    if (pthread_create(&t, NULL, serve, &r) != 0) abort();

    FFNetworkingState state = {};
    state.timeout = 5000; // the module's own timeout option; Mayhem bounds the exec anyway
    const char* err = ffNetworkingSendHttpRequest(&state, "127.0.0.1", port, "/json", "Accept: application/json\r\n");
    if (err == NULL) {
        FF_STRBUF_AUTO_DESTROY buffer = ffStrbufCreateA(4096);
        err = ffNetworkingRecvHttpResponse(&state, &buffer);
    } else {
        // the request never reached the server: unblock its accept()
        int c = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(port), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) };
        connect(c, (struct sockaddr*) &a, sizeof(a));
        close(c);
    }
    if (state.sockfd > 0) close(state.sockfd);
    ffNetworkingResetState(&state);
    pthread_join(t, NULL);
    return 0;
}
