#include "func.h"

int main(void) {
    /* 1. 프로그램과 게임에 필요한 자원을 초기화한다. */
    if (!initialize_app()) {
        return 1;
    }

    /* 2. 사용자가 종료할 때까지 메인 게임 루프를 실행한다. */
    run_app_loop();

    /* 3. 프로그램 종료 전에 사용한 자원을 정리한다. */
    shutdown_app();

    return 0;
}
