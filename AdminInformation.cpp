#include <iostream>
#include <vector>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <thread>
#include <mutex>
#include <algorithm>
#include <signal.h>
#include <fstream>
#include "AdminInformation.h"
#include "UserInformation.h"
using namespace std;
void AdminInformation::adminInitialize() 
{
	std::ofstream infile("chatContent.txt");
    sockfd = socket(AF_INET,SOCK_STREAM,0);
	if(sockfd == -1)
	{
		perror("socket failed!!");
	}

	//2.绑定服务器的IP和PORT
	struct sockaddr_in Serv;
	Serv.sin_family = AF_INET;
	Serv.sin_port=htons(this->getAdminPort());
	Serv.sin_addr.s_addr = inet_addr(this->getAdminIp().c_str());
	
	int ret = bind(sockfd,(struct sockaddr *)&Serv,sizeof(Serv));
	if(ret == -1)
	{
		perror("bind failed!!");
		close(sockfd);
	}
	
	//3.监听模式
	ret = listen(sockfd,10);
	if(ret == -1)
	{
		perror("listen failed!!");
		close(sockfd);
	}
    
	cout << "服务器初始化成功，正在监听: " << this->getAdminIp() << ":" << this->getAdminPort() << endl;

	// 忽略 SIGPIPE，防止向已关闭的 socket 发送时进程被终止
	signal(SIGPIPE, SIG_IGN);

	// 管理员输入线程：从 stdin 读取并广播到所有客户端
	thread adminInputThread([this, &infile]() {
		string line;
		string msg;
		string ip_port;
		while (true) {
			if(!getline(cin, line)) break;
			if(line.size() == 0) continue;
			if(line == "quit") {
				break;
			}
			if(line == "ip+port")
			{
				getline(cin, ip_port);
				getline(cin, msg);
				sendToOne(msg + "\n", ip_port);
				infile.open("chatContent.txt", ios::app);
				infile << "管理员对 " << ip_port << " 说: " << msg << endl;
				infile.close();
				
			}
			else 
			{
				this->broadcast(line + "\n");
				infile.open("chatContent.txt", ios::app);
				infile << "管理员广播: " << line << endl;
				infile.close();
			}
		}
	});
	adminInputThread.detach();

	// accept loop
	while (true) {
		struct sockaddr_in clie;
		socklen_t len = sizeof(clie);
		//4.阻塞等待连接
		int confd = accept(sockfd,(struct sockaddr *)&clie,&len);
		if(confd == -1)
		{
			perror("confd failed!!");
			continue;
		}

		{
			std::lock_guard<std::mutex> lk(clients_mutex);
			client_fds.push_back(confd);
			client_addrs[confd] = string("[") + string(inet_ntoa(clie.sin_addr)) + string(":") + to_string(ntohs(clie.sin_port)) + string("]");
			cout << "新客户端连接: " << client_addrs[confd] << endl;
		}

		printf("connect [%s][port:%d] sucess!!!!!\n",inet_ntoa(clie.sin_addr),ntohs(clie.sin_port));

		// 使用线程处理每个客户端的接收
		thread clientThread([this, confd, clie, &infile]() {
			char recv_buf[1024];
			while (true) {
				memset(recv_buf, 0, sizeof(recv_buf));
				int ret = recv(confd, recv_buf, sizeof(recv_buf)-1, 0);
				if(ret > 0) {
					printf("recv data[%s: %d]:%s\n",inet_ntoa(clie.sin_addr),ntohs(clie.sin_port),recv_buf);
					infile.open("chatContent.txt", ios::app);
					infile << client_addrs[confd] << " 说: " << recv_buf << endl;
					infile.close();
					if(strncmp(recv_buf,"byebye",6) == 0) {
						printf("connect [%s][port:%d] sucess exit!!\n",inet_ntoa(clie.sin_addr),ntohs(clie.sin_port));
						break;
					}
					const char *buf = "OK!!\n";
					send(confd,buf,strlen(buf),0);
				} else {
					break;
				}
			}
			close(confd);
			this->removeClient(confd);
		});
		clientThread.detach();
	}
}

void AdminInformation::broadcast(const std::string& msg) {
	std::lock_guard<std::mutex> lk(clients_mutex);
	for (auto it = client_fds.begin(); it != client_fds.end(); ) {
		int fd = *it;
		ssize_t ret = send(fd, msg.c_str(), msg.size(), 0);
		if (ret == -1) {
			it = client_fds.erase(it);
			client_addrs.erase(fd);
			close(fd);
		} else {
			++it;
		}
	}
}

void AdminInformation::sendToOne(const std::string& msg, std::string ip_port) {
	std::lock_guard<std::mutex> lk(clients_mutex);
	for (const auto& pair : client_addrs) {
		int fd = pair.first;
		const std::string& addr = pair.second;
		if (addr == ip_port) {
			ssize_t ret = send(fd, msg.c_str(), msg.size(), 0);
			if (ret == -1) {
				close(fd);
				client_fds.erase(std::remove(client_fds.begin(), client_fds.end(), fd), client_fds.end());
				client_addrs.erase(fd);
			}
			break;
		}
	}
}

void AdminInformation::removeClient(int fd) {
	std::lock_guard<std::mutex> lk(clients_mutex);
	auto it = std::find(client_fds.begin(), client_fds.end(), fd);
	if (it != client_fds.end()) 
	{
		client_fds.erase(it);
		client_addrs.erase(fd);
	}
}



