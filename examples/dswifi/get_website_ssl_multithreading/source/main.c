// SPDX-License-Identifier: Apache-2.0 OR GPL-2.0-or-later
//
// Copyright The Mbed TLS Contributors
// Copyright 2025-2026 Antonio Niño Díaz

// SSL client demonstration program. This is a modified version of the following
// example provided by Mbed TLS:
//
// https://github.com/Mbed-TLS/mbedtls/blob/v3.6.4/programs/ssl/ssl_client1.c
//
// Internally mbedtls_net_connect() connects to either IPv4 or IPv6 addresses
// depending on what it can resolve.
//
// This example shows how to connect to two websites at the same time and
// downlaod them from different threads.

#include <unistd.h>

#include <mbedtls/build_info.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/debug.h>
#include <mbedtls/entropy.h>
#include <mbedtls/error.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/platform.h>
#include <mbedtls/ssl.h>

#include <dswifi9.h>
#include <filesystem.h>
#include <nds.h>

// Default port for SSL
#define SERVER_PORT "443"

// Change this to get debug messages from Mbed TLS in the console
#define DEBUG_LEVEL 0

static PrintConsole topScreen;
static PrintConsole bottomScreen;

// This function will be called when Mbed TLS prints debug messages
static void my_debug(void *ctx, int level, const char *file, int line,
                     const char *str)
{
    (void)ctx;
    (void)level;

    printf("%s:%04d: %s", file, line, str);
}

static void wait_forever(void)
{
    printf("Press START to exit");

    while (1)
    {
        scanKeys();
        if (keysHeld() & KEY_START)
            exit(0);
        cothread_yield_irq(IRQ_VBLANK);
    }
}

comutex_t mutex;

static void getWebsiteSSL(PrintConsole *con, const char *certs,
                          const char *host, const char *path)
{
    int ret = 1, len;
    int exit_code = MBEDTLS_EXIT_FAILURE;
    mbedtls_net_context server_fd;
    uint32_t flags;
    unsigned char buf[1024];
    const char *pers = "ssl_client1";
    size_t total_bytes_read = 0;

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("Mbed TLS init\n");
    comutex_release(&mutex);

    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_x509_crt cacert;

#if defined(MBEDTLS_DEBUG_C)
    mbedtls_debug_set_threshold(DEBUG_LEVEL);
#endif

    // 0. Initialize the RNG and the session data

    mbedtls_net_init(&server_fd);
    mbedtls_ssl_init(&ssl);
    mbedtls_ssl_config_init(&conf);
    mbedtls_x509_crt_init(&cacert);
    mbedtls_ctr_drbg_init(&ctr_drbg);
    mbedtls_entropy_init(&entropy);

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("- Seeding RNG\n");
    comutex_release(&mutex);

    ret = mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy,
                                (const unsigned char *)pers, strlen(pers));
    if (ret != 0)
    {
        printf("  Error! ret = %d\n", ret);
        goto exit;
    }

    // 1. Initialize certificates

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("- Loading certs");
    comutex_release(&mutex);

    // In Linux, for example, they are stored in /etc/ssl/certs/
    ret = mbedtls_x509_crt_parse_file(&cacert, certs);
    if (ret < 0)
    {
        comutex_acquire(&mutex);
        consoleSelect(con);
        printf("\n  Error! ret = -0x%x\n", (unsigned int)-ret);
        comutex_release(&mutex);
        goto exit;
    }
    comutex_acquire(&mutex);
    consoleSelect(con);
    printf(" (%d skipped)\n", ret);
    comutex_release(&mutex);

    // 2. Start the connection

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("- Connecting to tcp/%s/%s\n", host, SERVER_PORT);
    comutex_release(&mutex);

    ret = mbedtls_net_connect(&server_fd, host, SERVER_PORT,
                              MBEDTLS_NET_PROTO_TCP); // TCP
    if (ret != 0)
    {
        printf("  Error! ret = %d\n", ret);
        goto exit;
    }

    // 3. Setup stuff

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("- Setting up SSL/TLS\n");
    comutex_release(&mutex);

    ret = mbedtls_ssl_config_defaults(&conf,
                                      MBEDTLS_SSL_IS_CLIENT,
                                      MBEDTLS_SSL_TRANSPORT_STREAM, // TCP
                                      MBEDTLS_SSL_PRESET_DEFAULT);
    if (ret != 0)
    {
        comutex_acquire(&mutex);
        consoleSelect(con);
        printf("  Config error! ret = %d\n", ret);
        comutex_release(&mutex);
        goto exit;
    }

    // MBEDTLS_SSL_VERIFY_OPTIONAL means that the certificates are checked but
    // any failure is ignored, which is useful for debugging. You need to set
    // DEBUG_LEVEL to a non-zero value if you want to see the error messages.
    //
    // If you use MBEDTLS_SSL_VERIFY_REQUIRED Mbed TLS will refuse to connect if
    // the certificates aren't valid, which is the right setting for a finished
    // program.
    mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_ca_chain(&conf, &cacert, NULL);
    mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &ctr_drbg);
    mbedtls_ssl_conf_dbg(&conf, my_debug, stdout);

    ret = mbedtls_ssl_setup(&ssl, &conf);
    if (ret != 0)
    {
        comutex_acquire(&mutex);
        consoleSelect(con);
        printf("  Setup error! ret = %d\n", ret);
        comutex_release(&mutex);
        goto exit;
    }

    ret = mbedtls_ssl_set_hostname(&ssl, host);
    if (ret != 0)
    {
        comutex_acquire(&mutex);
        consoleSelect(con);
        printf("  Set hostname error! ret = %d\n", ret);
        comutex_release(&mutex);
        goto exit;
    }

    mbedtls_ssl_set_bio(&ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL);

    ret = mbedtls_net_set_nonblock(&server_fd);
    if (ret != 0)
    {
        comutex_acquire(&mutex);
        consoleSelect(con);
        mbedtls_printf(" Set nonblock error! ret = %d\n", ret);
        comutex_release(&mutex);
        goto exit;
    }

    // 4. Handshake

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("- Doing SSL/TLS handshake\n");
    comutex_release(&mutex);

    while (1)
    {
        ret = mbedtls_ssl_handshake(&ssl);
        if (ret == 0)
            break;

        if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            comutex_acquire(&mutex);
            consoleSelect(con);
            printf("  Error! ret = -0x%x\n", (unsigned int)-ret);
            comutex_release(&mutex);
            goto exit;
        }
    }

    // 5. Verify the server certificate

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("- Verifying peer X.509 cert\n");
    comutex_release(&mutex);

    // In real life, we probably want to exit when ret != 0
    flags = mbedtls_ssl_get_verify_result(&ssl);
    if (flags != 0)
    {
        comutex_acquire(&mutex);
        consoleSelect(con);
        printf("  Error:\n");

        char vrfy_buf[512];
        mbedtls_x509_crt_verify_info(vrfy_buf, sizeof(vrfy_buf), "  ! ", flags);
        printf("%s\n", vrfy_buf);
        comutex_release(&mutex);
    }

    // 6. Send the GET request

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("- Send GET request\n");
    comutex_release(&mutex);

    len = snprintf((char *)buf, sizeof(buf),
            "GET %s HTTP/1.1\r\n"
            "Host: %s\r\n"
            "User-Agent: Nintendo DS\r\n"
            // Ask server to close the connection after the transfer is complete
            "Connection: close\r\n"
            "\r\n", path, host);

    while (1)
    {
        ret = mbedtls_ssl_write(&ssl, buf, len);
        if (ret > 0)
            break;

        if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            comutex_acquire(&mutex);
            consoleSelect(con);
            printf("  Error! ret = %d\n", ret);
            comutex_release(&mutex);
            goto exit;
        }
    }

    len = ret;

    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("  %d bytes written\n", len);

    // 7. Read the HTTP response

    printf("- Read response\n");
    comutex_release(&mutex);

    while (1)
    {
        len = sizeof(buf) - 1;
        memset(buf, 0, sizeof(buf));
        ret = mbedtls_ssl_read(&ssl, buf, len);

        if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            continue;
        }

        if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)
        {
            comutex_acquire(&mutex);
            consoleSelect(con);
            printf("\n[*] Connection closed by server\n");
            comutex_release(&mutex);
            break;
        }

        if (ret < 0)
        {
            comutex_acquire(&mutex);
            consoleSelect(con);
            printf("\n[*] Error! ret = %d\n", ret);
            comutex_release(&mutex);
            break;
        }

        if (ret == 0)
        {
            comutex_acquire(&mutex);
            consoleSelect(con);
            printf("\n[*] EOF\n");
            comutex_release(&mutex);
            break;
        }

        len = ret;

        total_bytes_read += len;

        comutex_acquire(&mutex);
        consoleSelect(con);
        printf("%s", (char *) buf);
        comutex_release(&mutex);
    }

    mbedtls_ssl_close_notify(&ssl);

    if (ret == 0 || ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)
    {
        exit_code = MBEDTLS_EXIT_SUCCESS;
    }

exit:

    if (exit_code != MBEDTLS_EXIT_SUCCESS)
    {
        char error_buf[100];
        mbedtls_strerror(ret, error_buf, 100);
        comutex_acquire(&mutex);
        consoleSelect(con);
        printf("\n%s\n", error_buf);
        fprintf(stderr, "%s\n", error_buf);
        comutex_release(&mutex);
    }

    mbedtls_net_free(&server_fd);
    mbedtls_x509_crt_free(&cacert);
    mbedtls_ssl_free(&ssl);
    mbedtls_ssl_config_free(&conf);
    mbedtls_ctr_drbg_free(&ctr_drbg);
    mbedtls_entropy_free(&entropy);

    // Send the result to the automated test script
    comutex_acquire(&mutex);
    consoleSelect(con);
    printf("Total: %zu bytes read\n", total_bytes_read);
    if (exit_code == MBEDTLS_EXIT_SUCCESS)
        fprintf(stderr, "[TEST] Success: %s%s\n", host, path);
    else
        fprintf(stderr, "[TEST] Failed: %s%s\n", host, path);
    comutex_release(&mutex);
}

typedef struct
{
    PrintConsole *con;
    const char *cert_path;
    const char *url_host;
    const char *url_path;
}
thread_settings_t;

int thread_entrypoint(void *arg)
{
    thread_settings_t *s = arg;
    getWebsiteSSL(s->con, s->cert_path, s->url_host, s->url_path);
    return 0;
}

int main(int argc, char *argv[])
{
    defaultExceptionHandler();

    // Redirect stderr to the no$gba debug console
    consoleDebugInit(DebugDevice_NOCASH);

    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);

    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);

    consoleInit(&topScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 3, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    consoleSelect(&topScreen);

    printf("NitroFS init\n");

    if (!nitroFSInit(NULL))
    {
        perror("nitroFSInit");
        wait_forever();
    }

    printf("WiFi init\n");

    if (!Wifi_InitDefault(WFC_CONNECT | WIFI_ATTEMPT_DSI_MODE))
    {
        printf("Can't connect to WiFi!\n");
        wait_forever();
    }

    printf("- Connected\n");

    // Setup time slicing to test things in the worst possible conditions.
    // 2000 IRQs per second (~33 per frame)
    cothread_setup_time_slicing_system_counter(2000);

    thread_settings_t settings1 =
    {
        .con = &topScreen,
        .cert_path = "/digitalfreedoms-org-chain.pem",
        .url_host = "digitalfreedoms.org",
        .url_path = "/en"
    };

    thread_settings_t settings2 =
    {
        .con = &bottomScreen,
        .cert_path = "/wildebeest1p-gnu-org-chain.pem",
        .url_host = "www.gnu.org",
        .url_path = "/"
    };

    cothread_create(thread_entrypoint, &settings1, 16 * 1024, COTHREAD_DETACHED);
    cothread_create(thread_entrypoint, &settings2, 16 * 1024, COTHREAD_DETACHED);

    while (1)
    {
        scanKeys();
        u16 keys_down = keysDown();
        if (keys_down & KEY_START)
            break;

        cothread_yield_irq(IRQ_VBLANK);
    }

    if (Wifi_DisconnectAP() != 0)
        printf("Error: Wifi_DisconnectAP()\n");

    Wifi_DisableWifi();

    return 0;
}
