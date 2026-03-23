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
#include "UserInformation.h"
#include "AdminInformation.h"
using namespace std;
bool UserInformation::connectToServer(AdminInformation &admin)
{
	//1.创建套接字 
	sockfd = socket(AF_INET,SOCK_STREAM,0);
	if(sockfd == -1)
	{
		perror("socket failed!!");
		return false;
	}

	//2.指定服务器的地址
	struct sockaddr_in Serv;
	Serv.sin_family = AF_INET;
	Serv.sin_port=htons(admin.getAdminPort());
	Serv.sin_addr.s_addr = inet_addr(admin.getAdminIp().c_str());
    
    //3.绑定到指定的本地 IP 与端口
    struct sockaddr_in Local;
    memset(&Local, 0, sizeof(Local));
    Local.sin_family = AF_INET;
    Local.sin_port = htons(this->getUserPort());
    Local.sin_addr.s_addr = inet_addr(this->getUserIp().c_str());
    if(bind(sockfd, (struct sockaddr*)&Local, sizeof(Local)) == -1)
    {
        perror("bind failed");
        close(sockfd);
        return false;
    }
	
	//4.连接服务器
	int ret = connect(sockfd,(struct sockaddr *)&Serv,sizeof(Serv));
	if(ret == -1)
	{
		perror("connect failed!!");
		return false;
	}
    else
    {
        cout << "连接服务器成功: " << admin.getAdminIp() << ":" << admin.getAdminPort() << endl;
    }
 
	return true;
}

bool UserInformation::disconnectToServer(AdminInformation &admin)
{
    sendMessage(admin,"byebye");
    char buf[1024]={0};
	recv(sockfd,buf,1023,0);
    if(strncmp(buf,"byebye",6) != 0)
    {
        cout << "服务器未确认断开连接请求" << endl;
        return false;
    }

    cout << "服务器已确认断开连接请求" << endl;
    shutdown(sockfd,SHUT_RDWR);
    std::cout << "已断开与服务器的连接: " << admin.getAdminIp() << ":" << admin.getAdminPort() << endl;
    return true;
}

bool UserInformation::sendMessage(AdminInformation &admin, std::string message)
{
    send(sockfd, message.c_str(), message.length(), 0);
    char buf[1024]={0};
	if(recv(sockfd,buf,1023,0) == -1)
	{
		perror("recv failed");
        return false;
	}
	
	printf("recv data[%s： %d]:%s\n",admin.getAdminIp().c_str(),admin.getAdminPort(),buf);
    return true;
}
    