// SPDX-License-Identifier: CC0-1.0
//
// SPDX-FileContributor: Antonio Niño Díaz, 2024-2026

// This example shows how to run a TCP server that starts a new thread whenever
// a client connects to it, and that thread is the one that communicates with
// that specific client.

#include <errno.h>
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

#define PORT_NUMBER 5000

// This variable is set to true when the main loop of the server ends
static bool stop_clients = false;

int client_handler_thread(void *arg)
{
    int fd = (int)arg;

    struct sockaddr_in peeraddr;
    socklen_t peeraddrlen;

    int ret = getpeername(fd, (struct sockaddr *) &peeraddr, &peeraddrlen);
    if (ret == -1)
        perror("getpeername()");

    char *peeraddr_str = inet_ntoa(peeraddr.sin_addr);
    printf("Client connected: %s\n", peeraddr_str);

    // Start handling client

    while (1)
    {
        if (stop_clients)
            break;

        char response_buffer[50];

        int recvd_len = read(fd, response_buffer, sizeof(response_buffer) - 1);
        if (recvd_len > 0)
        {
            response_buffer[recvd_len] = '\0'; // NULL-terminate

            printf("Received: [%s]\n", response_buffer);

            int xx, yy;
            if (sscanf(response_buffer, "(%d, %d)", &xx, &yy) == 2)
            {
                char send_buffer[20];
                snprintf(send_buffer, sizeof(send_buffer), "%d ", xx + yy);
                write(fd, send_buffer, strlen(send_buffer));
            }
        }
        else if (recvd_len == 0)
        {
            // The socket has been closed.
            break;
        }
    }

    close(fd);

    printf("Client disconnected: %s\n", peeraddr_str);

    return 0;
}

void server_start(void)
{
    printf("Creating socket...\n");

    int sfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sfd == -1)
    {
        perror("socket");
        return;
    }

    printf("Socket created!\n");

    // Put the socket in non-blocking mode:
    int opt = 1;
    int rc = ioctl(sfd, FIONBIO, (char *)&opt);
    if (rc < 0)
    {
        perror("ioctl()");
        close(sfd);
        return;
    }

    printf("Binding socket...\n");

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    //servaddr.sin_addr = 0; // Leave this as 0
    servaddr.sin_port = htons(PORT_NUMBER);

    if (bind(sfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) != 0)
    {
        printf("Cannot bind socket\n");
        close(sfd);
        return;
    }

    printf("Starting to listen...\n");

    if (listen(sfd, 10) != 0)
    {
        fprintf(stderr, "Cannot listen to socket\n");
        close(sfd);
        return;
    }

    printf("Loop start. Press A to end.\n");

    consoleSelect(&bottomScreen);

    struct pollfd pollers[10];
    nfds_t poller_count = 1;
    pollers[0].fd = sfd;
    pollers[0].events = POLLIN;

    stop_clients = false;

    while (1)
    {
        scanKeys();
        uint16_t keys_held = keysHeld();
        if (keys_held & KEY_A)
        {
            stop_clients = true;
            break;
        }

        int ready = poll(pollers, poller_count, 10);
        if (ready == -1)
        {
            printf("Got bad return from poll, errno=%d\n", errno);
            break;

        }
        else if (ready == 0)
        {
             // poll timeout
        }
        else
        {
            if (pollers[0].revents & POLLIN)
            {
                socklen_t clen = 0;
                struct sockaddr_in cliaddr;
                int result = accept(pollers[0].fd, (struct sockaddr*)&cliaddr, &clen);
                if (errno == EWOULDBLOCK || errno == EAGAIN)
                {
                    printf("Nothing to accept!\n");
                }
                else
                {
                    //printf("Got connection with poll\n");
                    cothread_create(client_handler_thread, (void *)result,
                                    8 * 1024, COTHREAD_DETACHED);
                }
            }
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

    server_start();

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
