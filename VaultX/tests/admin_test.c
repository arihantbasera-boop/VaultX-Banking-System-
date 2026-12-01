
#include "admin.h"

int main(void) {
    if (admin_login())
        admin_menu();

    return 0;
}
