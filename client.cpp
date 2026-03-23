#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <thread>
#include <atomic>
#include <iostream>
#include <string>

int main(int argc,char *argv[])
{
	if(!(argc == 3 || argc == 5))
	{
		printf("Usage: %s <SERVER_IP> <SERVER_PORT> [<LOCAL_IP> <LOCAL_PORT>]\n", argv[0]);
		return -1;
	}
	int sockfd = socket(AF_INET,SOCK_STREAM,0);
	if(sockfd == -1)
	{
		perror("socket failed!!");
		return -1;
	}
	struct sockaddr_in Serv;
	Serv.sin_family = AF_INET;
	Serv.sin_port=htons(atoi(argv[2]));
	Serv.sin_addr.s_addr = inet_addr(argv[1]);
    
	if(argc == 5)
	{
		struct sockaddr_in Local;
		memset(&Local, 0, sizeof(Local));
		Local.sin_family = AF_INET;
		Local.sin_port = htons(atoi(argv[4]));
		Local.sin_addr.s_addr = inet_addr(argv[3]);
		if(bind(sockfd, (struct sockaddr*)&Local, sizeof(Local)) == -1)
		{
			perror("bind failed");
			close(sockfd);
			return -1;
		}
	}
	int ret = connect(sockfd,(struct sockaddr *)&Serv,sizeof(Serv));
	if(ret == -1)
	{
		perror("connect failed!!");
		return -1;
	}

	std::atomic<bool> running(true);

	// 接收线程：持续打印来自服务器的消息（包括被动推送）
	std::thread recvThread([&]() {
		char buf[1024];
		while (running) {
			memset(buf, 0, sizeof(buf));
			int n = recv(sockfd, buf, sizeof(buf)-1, 0);
			if (n > 0) {
				printf("recv data[%s]:%s\n", argv[1], buf);
			} else if (n == 0) {
				printf("server closed connection\n");
				running = false;
				break;
			} else {
				perror("recv failed");
				running = false;
				break;
			}
		}
	});

	// 发送主线程：读取 stdin 并发送
	while (running) {
		std::string line;
		if(!std::getline(std::cin, line)) break;
		if(line.size() == 0) continue;
		ssize_t s = send(sockfd, line.c_str(), line.size(), 0);
		if (s <= 0) {
			perror("send failed");
			break;
		}
		if(line == "byebye") {
			running = false;
			break;
		}
	}

	shutdown(sockfd, SHUT_RDWR);
	close(sockfd);
	if(recvThread.joinable()) recvThread.join();

	return 0;
}
