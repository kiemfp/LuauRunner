#include <Windows.h>
#include <iostream>

int main() { // feito com ia, tava com preguiça
    const char* pipeName = R"(\\.\pipe\MeuPipeConsole)";

    HANDLE hPipe = CreateNamedPipeA(
        pipeName,
        PIPE_ACCESS_INBOUND,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
        1,
        0, 0,
        0,
        NULL
    );

    if (hPipe == INVALID_HANDLE_VALUE) {
        std::cerr << "[Aux] Falha ao criar pipe.\n";
        return 1;
    }

    std::cout << "[Aux] Aguardando conexão...\n";

    BOOL connected = ConnectNamedPipe(hPipe, NULL) ? TRUE : (GetLastError() == ERROR_PIPE_CONNECTED);
    if (!connected) {
        std::cerr << "[Aux] Falha ao conectar.\n";
        CloseHandle(hPipe);
        return 1;
    }

    std::cout << "[Aux] Conectado! Recebendo mensagens...\n";

    char buffer[512];
    DWORD bytesRead;
    while (true) {
        BOOL ok = ReadFile(hPipe, buffer, sizeof(buffer) - 1, &bytesRead, NULL);
        if (!ok || bytesRead == 0) break;

        buffer[bytesRead] = '\0';
        std::cout << buffer << std::endl;
    }

    CloseHandle(hPipe);
    return 0;
}
