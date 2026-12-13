// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2024-2026

// This demo connects to a server and sends and receives data from it.

#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <nds.h>
#include <dswifi9.h>

static PrintConsole topScreen;
static PrintConsole bottomScreen;

#define PORT_NUMBER "5000"

void client_start(const char *server_ip)
{
    printf("Getting address info:\n");

    struct addrinfo hint;

    hint.ai_flags = AI_CANONNAME;
    hint.ai_family = AF_UNSPEC;     // Allow IPv4 and IPv6
    hint.ai_socktype = SOCK_STREAM; // TCP
    hint.ai_protocol = 0;
    hint.ai_addrlen = 0;
    hint.ai_canonname = NULL;
    hint.ai_addr = NULL;
    hint.ai_next = NULL;

    struct addrinfo *result, *rp;

    int err = getaddrinfo(server_ip, PORT_NUMBER, &hint, &result);
    if (err != 0)
    {
        printf("getaddrinfo(): %d\n", err);
        return;
    }

    struct addrinfo *found_rp = NULL;

    for (rp = result; rp != NULL; rp = rp->ai_next)
    {
        struct sockaddr_in *sinp;
        const char *addr;
        char buf[1024];

        printf("- Canonical Name:\n  %s\n", rp->ai_canonname);
        if (rp->ai_family == AF_INET)
        {
            // This should never happen because we have explicitly asked for
            // IPv6 addresses, but let's keep it here for reference.
            printf("- AF_INET\n");

            sinp = (struct sockaddr_in *)rp->ai_addr;
            addr = inet_ntop(AF_INET, &sinp->sin_addr, buf, sizeof(buf));

            printf("  %s:%d\n", addr, ntohs(sinp->sin_port));

            found_rp = rp;
            break;
        }
        else if (rp->ai_family == AF_INET6)
        {
            printf("- AF_INET6\n");

            sinp = (struct sockaddr_in *)rp->ai_addr;
            addr = inet_ntop(AF_INET6, &sinp->sin_addr, buf, sizeof(buf));

            printf("  [%s]:%d\n", addr, ntohs(sinp->sin_port));

            found_rp = rp;
            break;
        }
    }

    if (found_rp == NULL)
    {
        printf("Can't find IP info!\n");
        freeaddrinfo(result);
        return;
    }

    printf("IP info found!\n");

    int sfd = socket(found_rp->ai_family, found_rp->ai_socktype, found_rp->ai_protocol);
    if (sfd == -1)
    {
        perror("socket");
        freeaddrinfo(result);
        return;
    }

    printf("Socket created!\n");

    if (connect(sfd, found_rp->ai_addr, found_rp->ai_addrlen) == -1)
    {
        perror("connect");
        close(sfd);
        freeaddrinfo(result);
        return;
    }

    freeaddrinfo(result);

    printf("Connected to server!\n");

    // Put the socket in non-blocking mode:
    int opt = 1;
    int rc = ioctl(sfd, FIONBIO, (char *)&opt);
    if (rc < 0)
    {
        perror("ioctl()");
        close(sfd);
        return;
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

            static char send_text[30];
            snprintf(send_text, sizeof(send_text), "(%d, %d)\n",
                     touch_pos.px, touch_pos.py);

            printf("Sending [%s]\n", send_text);

            // Don't send the position every frame
            frame_count++;
            if (frame_count == 5)
            {
                frame_count = 0;

                if (write(sfd, send_text, strlen(send_text)) == -1)
                    perror("write()");
            }
        }

        int recvd_len = read(sfd, response_buffer, sizeof(response_buffer) - 1);
        if (recvd_len > 0)
        {
            response_buffer[recvd_len] = '\0'; // NULL-terminate
        }
        else if (recvd_len == 0)
        {
            // The socket has been closed.
            consoleSelect(&topScreen);
            printf("Connection closed by server\n");
            break;
        }

        cothread_yield_irq(IRQ_VBLANK);
    }

    consoleSelect(&topScreen);

    printf("Shutting down socket...\n");

    // It's good practice to shutdown the socket.
    if (shutdown(sfd, 0) != 0)
    {
        perror("shutdown()");
    }

    printf("Closing socket...\n");

    // Remove the socket.
    if (close(sfd) != 0)
    {
        perror("close()");
    }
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

    printf("Initializing WiFi...\n");

    if (!Wifi_InitDefault(WFC_CONNECT | WIFI_ATTEMPT_DSI_MODE))
    {
        printf("Can't connect to WiFi!\n");
        goto end;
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

    client_start(server_ip);

end:
    consoleSelect(&topScreen);

    printf("End of demo!\n");
    printf("\n");
    printf("Press START to exit");

    while (1)
    {
        cothread_yield_irq(IRQ_VBLANK);
        scanKeys();
        if (keysHeld() & KEY_START)
            break;
    }

    return 0;
}
