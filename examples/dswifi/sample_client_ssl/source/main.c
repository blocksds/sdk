// SPDX-License-Identifier: Apache-2.0 OR GPL-2.0-or-later
//
// Copyright The Mbed TLS Contributors
// Copyright 2025-2026 Antonio Niño Díaz

// This demo connects to a server and sends and receives data from it using SSL.
//
// SSL client demonstration program. This is a modified version of the following
// example provided by Mbed TLS:
//
// https://github.com/Mbed-TLS/mbedtls/blob/v3.6.4/programs/ssl/ssl_client1.c
//
// Internally mbedtls_net_connect() connects to either IPv4 or IPv6 addresses
// depending on what it can resolve.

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

#define PORT_NUMBER "5000"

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

static void client_start(const char *certs, const char *host)
{
    int ret = 1;
    int exit_code = MBEDTLS_EXIT_FAILURE;
    mbedtls_net_context server_fd;
    uint32_t flags;
    const char *pers = "ssl_client1";

    printf("Mbed TLS init\n");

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

    printf("- Seeding RNG\n");

    ret = mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy,
                                (const unsigned char *)pers, strlen(pers));
    if (ret != 0)
    {
        printf("  Error! ret = %d\n", ret);
        goto exit;
    }

    // 1. Initialize certificates

    printf("- Loading certs");

    // In Linux, for example, they are stored in /etc/ssl/certs/
    ret = mbedtls_x509_crt_parse_file(&cacert, certs);
    if (ret < 0)
    {
        printf("\n  Error! ret = -0x%x\n", (unsigned int)-ret);
        goto exit;
    }
    printf(" (%d skipped)\n", ret);

    // 2. Start the connection

    printf("- Connecting to tcp/%s/%s\n", host, PORT_NUMBER);

    ret = mbedtls_net_connect(&server_fd, host, PORT_NUMBER,
                              MBEDTLS_NET_PROTO_TCP); // TCP
    if (ret != 0)
    {
        printf("  Error! ret = %d\n", ret);
        goto exit;
    }

    // 3. Setup stuff

    printf("- Setting up SSL/TLS\n");

    ret = mbedtls_ssl_config_defaults(&conf,
                                      MBEDTLS_SSL_IS_CLIENT,
                                      MBEDTLS_SSL_TRANSPORT_STREAM, // TCP
                                      MBEDTLS_SSL_PRESET_DEFAULT);
    if (ret != 0)
    {
        printf("  Config error! ret = %d\n", ret);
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
        printf("  Setup error! ret = %d\n", ret);
        goto exit;
    }

    ret = mbedtls_ssl_set_hostname(&ssl, host);
    if (ret != 0)
    {
        printf("  Set hostname error! ret = %d\n", ret);
        goto exit;
    }

    mbedtls_ssl_set_bio(&ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL);

    ret = mbedtls_net_set_nonblock(&server_fd);
    if (ret != 0)
    {
        mbedtls_printf(" Set nonblock error! ret = %d\n", ret);
        goto exit;
    }

    // 4. Handshake

    printf("- Doing SSL/TLS handshake\n");

    while (1)
    {
        ret = mbedtls_ssl_handshake(&ssl);
        if (ret == 0)
            break;

        if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            printf("  Error! ret = -0x%x\n", (unsigned int)-ret);
            goto exit;
        }
    }

    // 5. Verify the server certificate

    printf("- Verifying peer X.509 cert\n");

    // In real life, we probably want to exit when ret != 0
    flags = mbedtls_ssl_get_verify_result(&ssl);
    if (flags != 0)
    {
        printf("  Error:\n");

        char vrfy_buf[512];
        mbedtls_x509_crt_verify_info(vrfy_buf, sizeof(vrfy_buf), "  ! ", flags);
        printf("%s\n", vrfy_buf);
    }

    printf("Loop start. Press A to end.\n");

    int frame_count = 0;
    char response_buffer[50];

    consoleSelect(&bottomScreen);

    while (1)
    {
        // Read key input.
        scanKeys();
        uint16_t keys_held = keysHeld();
        if (keys_held & KEY_A)
            break;

        consoleClear();

        printf("Received: [%s]\n", response_buffer);

        if (keys_held & KEY_TOUCH)
        {
            touchPosition touch_pos;
            touchRead(&touch_pos);

            char send_text[30];
            snprintf(send_text, sizeof(send_text), "(%d, %d)\n",
                     touch_pos.px, touch_pos.py);

            printf("Sending [%s]\n", send_text);

            // Don't send the position every frame
            frame_count++;
            if (frame_count == 5)
            {
                frame_count = 0;

                ret = mbedtls_ssl_write(&ssl, (unsigned char *)send_text, strlen(send_text));
                if (ret < 0)
                {
                    if (ret != MBEDTLS_ERR_SSL_WANT_READ && ret != MBEDTLS_ERR_SSL_WANT_WRITE)
                    {
                        printf("  write error! ret = %d\n", ret);
                        goto exit;
                    }
                }
            }
        }

        ret = mbedtls_ssl_read(&ssl, (unsigned char *)response_buffer, sizeof(response_buffer) - 1);

        if (ret == MBEDTLS_ERR_SSL_WANT_READ || ret == MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            // Do nothing
        }
        else if (ret == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY)
        {
            printf("\n[*] Connection closed by server\n");
            break;
        }
        else if (ret < 0)
        {
            printf("\n[*] read error! ret = %d\n", ret);
            break;
        }
        else if (ret == 0)
        {
            printf("\n[*] EOF\n");
            break;
        }

        response_buffer[ret] = '\0'; // NULL-terminate

        cothread_yield_irq(IRQ_VBLANK);
    }

    consoleSelect(&topScreen);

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
        printf("\n%s\n", error_buf);
        fprintf(stderr, "%s\n", error_buf);
    }

    mbedtls_net_free(&server_fd);
    mbedtls_x509_crt_free(&cacert);
    mbedtls_ssl_free(&ssl);
    mbedtls_ssl_config_free(&conf);
    mbedtls_ctr_drbg_free(&ctr_drbg);
    mbedtls_entropy_free(&entropy);
}

// Callback called whenever the keyboard is pressed so that a character is
// printed on the screen.
void on_key_pressed(int key)
{
   if (key > 0)
      printf("%c", key);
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

    consoleInit(&topScreen, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottomScreen, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 3, false, true);

    // Load demo keyboard
    Keyboard *kbd = keyboardDemoInit();
    kbd->OnKeyPressed = on_key_pressed;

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

    printf("Connected!\n");

    // Get network information

    // ASSOCSTATUS_ASSOCIATED is reached if we have an IPv4 or IPv6 address.
    // DHCP for IPv4 is faster than DHCPv6, and this demo focuses on
    // selecting IPv6 or IPv4, so we need to wait for an address to be
    // assigned to us. However, this may never happen if the network doesn't
    // support IPv6, so we can't wait forever.
    //
    // You can remove this wait loop if you want. This is only here so that
    // the example can use IPv6 easier.
    printf("Waiting for an IPv6 address...\n");

    struct in6_addr ipv6 = { 0 };

    unsigned int timeout = 5 * 60; // 5 seconds

    while (1)
    {
        cothread_yield_irq(IRQ_VBLANK);
        if (Wifi_GetIPv6(&ipv6))
            break;

        timeout--;
        if (timeout == 0)
        {
            printf("Can't get IPv6 address\n");
            break;
        }
    }

    consoleSelect(&topScreen);

    struct in_addr ip = { 0 }, gateway = { 0 }, mask = { 0 };
    struct in_addr dns1 = { 0 }, dns2 = { 0 };
    ip = Wifi_GetIPInfo(&gateway, &mask, &dns1, &dns2);

    printf("\n");
    printf("Connection information:\n");
    printf("\n");
    printf("IP:      %s\n", inet_ntoa(ip));
    printf("Gateway: %s\n", inet_ntoa(gateway));
    printf("Mask:    %s\n", inet_ntoa(mask));
    printf("DNS1:    %s\n", inet_ntoa(dns1));
    printf("DNS2:    %s\n", inet_ntoa(dns2));
    printf("\n");
    char buf[128];
    printf("IP: %s\n", inet_ntop(AF_INET6, &ipv6, buf, sizeof(buf)));

    consoleSelect(&bottomScreen);

    printf("Type server IP/hostname:\n\n");

    char server_ip[30];
    scanf("%29s", server_ip);

    consoleClear();

    consoleSelect(&topScreen);

    printf("\n");
    printf("Server: %s\n", server_ip);

    client_start("/cert.pem", server_ip);

    if (Wifi_DisconnectAP() != 0)
        printf("Error: Wifi_DisconnectAP()\n");

    Wifi_DisableWifi();

    printf("\nPress START to exit!\n");

    while (1)
    {
        cothread_yield_irq(IRQ_VBLANK);
        scanKeys();
        if (keysHeld() & KEY_START)
            break;
    }

    return 0;
}
