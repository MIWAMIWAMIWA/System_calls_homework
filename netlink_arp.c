#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <arpa/inet.h>

#define BUF_SIZE 8192 

int main() {
    int sock;
    char buf[BUF_SIZE];

    struct {
        struct nlmsghdr nlh; // netlink header
        struct ndmsg ndm;    // structure of messages from arp about neighbours
    } req;

    //raw netlink socket
    sock = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (sock < 0) {
        perror("error creation socket");
        return -1;
    }

    //forming reqeust to kernel
    memset(&req, 0, sizeof(req));
    req.nlh.nlmsg_len = NLMSG_LENGTH(sizeof(struct ndmsg));
    req.nlh.nlmsg_type = RTM_GETNEIGH;             // get neighbours
    req.nlh.nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP; // dump mean all results
    req.ndm.ndm_family = AF_INET;                  // local ipv4

    //sending request
    if (send(sock, &req, req.nlh.nlmsg_len, 0) < 0) {
        perror("Помилка відправки запиту");
        close(sock);
        return -1;
    }

    //reading and working with response
    int len;
    printf("%-18s | %-20s\n", "IP address", "MAC address");
    printf("-------------------+--------------------\n");

    while ((len = recv(sock, buf, sizeof(buf), 0)) > 0) {
        struct nlmsghdr *nlh;
        
        //can be multiple objects in 1 packet
        for (nlh = (struct nlmsghdr *)buf; NLMSG_OK(nlh, len); nlh = NLMSG_NEXT(nlh, len)) {
            
           // if kernel sends end of results
            if (nlh->nlmsg_type == NLMSG_DONE) {
                close(sock);
                return 0;
            }

            //getting data of neighbour
            struct ndmsg *ndm = NLMSG_DATA(nlh);
            struct rtattr *rta = (struct rtattr *) ((char *) ndm + NLMSG_ALIGN(sizeof(struct ndmsg)));
            int rtl = nlh->nlmsg_len - NLMSG_LENGTH(sizeof(struct ndmsg));

            char ip_str[INET_ADDRSTRLEN] = {0};
            unsigned char mac[6] = {0};
            int has_ip = 0, has_mac = 0;

            //searching in attributes for ip and mac 
            for (; RTA_OK(rta, rtl); rta = RTA_NEXT(rta, rtl)) {
                if (rta->rta_type == NDA_DST) { // Destination IP
                    inet_ntop(AF_INET, RTA_DATA(rta), ip_str, sizeof(ip_str));
                    has_ip = 1;
                }
                if (rta->rta_type == NDA_LLADDR) { // MAC
                    memcpy(mac, RTA_DATA(rta), 6);
                    has_mac = 1;
                }
            }

            // only ip and mac targets
            if (has_ip && has_mac) {
                printf("%-18s | %02x:%02x:%02x:%02x:%02x:%02x\n", 
                        ip_str, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            }
        }
    }

    close(sock);
    return 0;
}