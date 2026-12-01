/*
 * Checks the request parsing in http.c, including the length checks that
 * stop long request lines and headers from overflowing fixed-size buffers.
 * Build and run with "make test"; it is compiled with AddressSanitizer, so
 * any out-of-bounds write fails the test.
 */
#include "http.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failures;

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            fprintf(stderr, "%s:%d: check failed: %s\n",                \
                    __FILE__, __LINE__, #cond);                         \
            failures++;                                                 \
        }                                                               \
    } while (0)

/* Feeds text to fd as if a client had sent it. */
static int client(const char *text)
{
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
        perror("socketpair");
        exit(1);
    }
    if (write(sv[0], text, strlen(text)) != (ssize_t) strlen(text)) {
        perror("write");
        exit(1);
    }
    close(sv[0]);
    return sv[1];
}

static const char *headers(const char *text)
{
    int fd = client(text);
    const char *result = http_request_headers(fd);
    close(fd);
    return result;
}

static const char *request_line(const char *text, char *reqpath)
{
    static char env[8192];
    size_t env_len = sizeof(env);
    int fd = client(text);
    const char *result = http_request_line(fd, reqpath, env, &env_len);
    close(fd);
    return result;
}

static char *repeat(char c, size_t n)
{
    char *s = malloc(n + 1);
    memset(s, c, n);
    s[n] = '\0';
    return s;
}

static void test_url_decode(void)
{
    char out[64];
    url_decode(out, "/a%20b+c%2Fd");
    CHECK(strcmp(out, "/a b c/d") == 0);
}

static void test_request_line(void)
{
    char reqpath[4096];
    CHECK(request_line("GET /zoobar/index.cgi?x=1 HTTP/1.0\r\n", reqpath) == NULL);
    CHECK(strcmp(reqpath, "/zoobar/index.cgi") == 0);
    CHECK(request_line("DELETE / HTTP/1.0\r\n", reqpath) != NULL);
    CHECK(request_line("GET nopath HTTP/1.0\r\n", reqpath) != NULL);

    /* A request line longer than the read limit is refused, not copied. */
    char *path = repeat('/', 5000);
    char *req = malloc(6000);
    snprintf(req, 6000, "GET %s HTTP/1.0\r\n", path);
    CHECK(request_line(req, reqpath) != NULL);
    free(path);
    free(req);
}

static void test_headers(void)
{
    CHECK(headers("Cookie: abc\r\nX-Test: a%20b\r\nContent-Length: 4\r\n\r\n") == NULL);
    CHECK(strcmp(getenv("HTTP_COOKIE"), "abc") == 0);
    CHECK(strcmp(getenv("HTTP_X_TEST"), "a b") == 0);
    CHECK(strcmp(getenv("CONTENT_LENGTH"), "4") == 0);
    CHECK(headers("NoColon value\r\n\r\n") != NULL);

    char *big = repeat('A', 3000);
    char *req = malloc(4000);

    snprintf(req, 4000, "Cookie: %s\r\n\r\n", big);
    const char *result = headers(req);
    CHECK(result != NULL && strcmp(result, "Header value too long") == 0);

    snprintf(req, 4000, "%s: x\r\n\r\n", big);
    result = headers(req);
    CHECK(result != NULL && strcmp(result, "Header name too long") == 0);

    free(big);
    free(req);
}

int main(void)
{
    test_url_decode();
    test_request_line();
    test_headers();
    if (failures) {
        fprintf(stderr, "%d check(s) failed\n", failures);
        return 1;
    }
    printf("All http.c checks passed\n");
    return 0;
}
