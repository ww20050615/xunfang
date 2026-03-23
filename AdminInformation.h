#include <vector>
#include <string>
#include <netinet/in.h>
#include <mutex>
#include <map>
class UserInformation;
class AdminInformation 
{
    private:
        std::string username_;
        std::string password_;
        std::string adminIp_;
        int adminPort_;
        int sockfd;
        std::vector<int> client_fds;
        std::map<int, std::string> client_addrs; // fd -> "ip:port"
        std::mutex clients_mutex;
     public:
        AdminInformation(std::string user, std::string pass, std::string ip, int port) 
        : username_(user), password_(pass), adminIp_(ip), adminPort_(port), sockfd(-1) 
        {}

        std::string getUsername() {return username_;}
        std::string getPassword() {return password_;}
        std::string getAdminIp() {return adminIp_;}
        int getAdminPort() {return adminPort_;}
        void setUsername(std::string& user) {username_ = user;}
        void setPassword(std::string& pass) {password_ = pass;}
        void setAdminIp(std::string& ip) {adminIp_ = ip;}
        void setAdminPort(int port) {adminPort_ = port;}

        void adminInitialize();
        void broadcast(const std::string& msg);
        void sendToOne(const std::string& msg, std::string ip_port);
        void removeClient(int fd);
};
