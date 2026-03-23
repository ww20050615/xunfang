#include <string>
class AdminInformation;
class UserInformation 
{
    private:
        std::string username_;
        std::string password_;
        std::string userIp_;
        int userPort_;
        int sockfd;
    public:
    UserInformation(std::string user, std::string pass, std::string ip, int port) 
    : username_(user), password_(pass), userIp_(ip), userPort_(port) 
    {}

    std::string getUsername() {return username_;}
    std::string getPassword() {return password_;}
    std::string getUserIp() {return userIp_;}
    int getUserPort() {return userPort_;}
    void setUsername(std::string& user) {username_ = user;}
    void setPassword(std::string& pass) {password_ = pass;}
    void setUserIp(std::string& ip) {userIp_ = ip;}
    void setUserPort(int port) {userPort_ = port;}

    bool connectToServer(AdminInformation &admin);
    bool disconnectToServer(AdminInformation &admin);
    bool sendMessage(AdminInformation &admin, std::string message);
};
