#include "AdminInformation.h"
#include "UserInformation.h"

using namespace std;
int main()
{
    AdminInformation admin("admin", "admin123", "0.0.0.0", 8888);
    admin.adminInitialize();
    return 0;
}