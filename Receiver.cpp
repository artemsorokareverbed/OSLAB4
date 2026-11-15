#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include <cstring>
#include <windows.h>

using namespace std;

const int MSG_LEN = 20;
const int HEADER_SIZE = 3 * sizeof(int);

int main() {
    char fileName[100];
    int choice;
    cout << "How to get the file name?" << endl;
    cout << "1 - enter from console" << endl;
    cout << "2 - get from environment variable" << endl;
    cin >> choice;

    if (choice == 1) {
        cout << "Enter binary file name: ";
        cin >> fileName;
    }
    else if (choice == 2) {
        char* buffer = NULL;
        size_t bufferSize = 0;
        errno_t err = _dupenv_s(&buffer, &bufferSize, "Soroka");
        if (err != 0 || buffer == NULL) {
            cout << "Environment variable Soroka not found!" << endl;
            system("pause");
            return 1;
        }
        strcpy_s(fileName, buffer);
        free(buffer);
        cout << "File name from environment variable: " << fileName << endl;
    }
    else {
        cout << "Wrong choice" << endl;
        system("pause");
        return 1;
    }

    int n;
    cout << "Enter number of records in file: ";
    cin >> n;

    ofstream fout(fileName, ios::binary);
    int head = 0;
    int tail = 0;
    fout.write((char*)&head, sizeof(int));
    fout.write((char*)&tail, sizeof(int));
    fout.write((char*)&n, sizeof(int));
    char empty[MSG_LEN] = { 0 };
    for (int i = 0; i < n; i++) {
        fout.write(empty, MSG_LEN);
    }
    fout.close();

    HANDLE hMutex = CreateMutexA(NULL, FALSE, "FileMutex");
    HANDLE hEmpty = CreateSemaphoreA(NULL, n, n, "EmptySem");
    HANDLE hFull = CreateSemaphoreA(NULL, 0, n, "FullSem");

    int senderCount;
    cout << "Enter number of Sender processes: ";
    cin >> senderCount;

    HANDLE hReady = CreateSemaphoreA(NULL, 0, senderCount, "ReadySem");
    HANDLE* hProcesses = new HANDLE[senderCount];
    string cmd = "Sender.exe ";
    cmd += fileName;

    for (int i = 0; i < senderCount; i++) {
        STARTUPINFOA si;
        PROCESS_INFORMATION pi;
        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        ZeroMemory(&pi, sizeof(pi));

        char cmdLine[200];
        strcpy_s(cmdLine, cmd.c_str());

        if (!CreateProcessA(NULL, cmdLine, NULL, NULL, FALSE,
            CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
            cout << "Failed to start Sender " << i << endl;
            return 1;
        }
        hProcesses[i] = pi.hProcess;
        CloseHandle(pi.hThread);
    }

    for (int i = 0; i < senderCount; i++) {
        WaitForSingleObject(hReady, INFINITE);
    }
    cout << "All Senders are ready" << endl;

    int command;
    while (true) {
        cout << "1 - read message, 2 - exit: ";
        cin >> command;

        if (command == 1) {
            WaitForSingleObject(hFull, INFINITE);
            WaitForSingleObject(hMutex, INFINITE);

            fstream f(fileName, ios::in | ios::out | ios::binary);
            f.read((char*)&head, sizeof(int));

            char message[MSG_LEN];
            f.seekg(HEADER_SIZE + head * MSG_LEN, ios::beg);
            f.read(message, MSG_LEN);

            head = (head + 1) % n;
            f.seekp(0, ios::beg);
            f.write((char*)&head, sizeof(int));
            f.close();

            ReleaseMutex(hMutex);
            ReleaseSemaphore(hEmpty, 1, NULL);

            cout << "Message: " << message << endl;
        }
        else if (command == 2) {
            break;
        }
        else {
            cout << "Wrong command" << endl;
        }
    }

    for (int i = 0; i < senderCount; i++) {
        CloseHandle(hProcesses[i]);
    }
    delete[] hProcesses;
    CloseHandle(hMutex);
    CloseHandle(hEmpty);
    CloseHandle(hFull);
    CloseHandle(hReady);

    return 0;
}
