# 1. netlink socket program to read neighbours in ARP table

## to execute

```bash
gcc netlink_arp.c -o netlink_arp
./netlink_arp
```

# 2. nonblock socket server 

## to execute

```bash
gcc nonblock_udp_server.c -o udp_server
./udp_server
```

## to test (needs second terminal)

```bash
echo 'Hello from client' | nc -u 127.0.0.1 8080
```