#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <windows.h>

using namespace std;

const int MSG_LEN = 20;
const int HEADER_SIZE = 3 * sizeof(int);

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "File name was not passed" << endl;
        system("pause");
        return 1;
    }
    char* fileName = argv[1];

    HANDLE hMutex = OpenMutexA(MUTEX_ALL_ACCESS, FALSE, "FileMutex");
    HANDLE hEmpty = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, "EmptySem");
    HANDLE hFull = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, "FullSem");
    HANDLE hReady = OpenSemaphoreA(SEMAPHORE_ALL_ACCESS, FALSE, "ReadySem");

    if (hMutex == NULL || hEmpty == NULL || hFull == NULL || hReady == NULL) {
        cout << "Failed to open synchronization objects" << endl;
        system("pause");
        return 1;
    }

    int n;
    ifstream fin(fileName, ios::binary);
    fin.seekg(2 * sizeof(int), ios::beg);
    fin.read((char*)&n, sizeof(int));
    fin.close();

    ReleaseSemaphore(hReady, 1, NULL);

    int command;
    while (true) {
        cout << "1 - send message, 2 - exit: ";
        cin >> command;

        if (command == 1) {
            string text;
            cout << "Enter message (less than 20 characters): ";
            cin.ignore();
            getline(cin, text);

            if (text.length() >= MSG_LEN) {
                cout << "Message is too long" << endl;
                continue;
            }

            char message[MSG_LEN] = { 0 };
            strcpy_s(message, text.c_str());

            WaitForSingleObject(hEmpty, INFINITE);
            WaitForSingleObject(hMutex, INFINITE);

            fstream f(fileName, ios::in | ios::out | ios::binary);
            int tail;
            f.seekg(sizeof(int), ios::beg);
            f.read((char*)&tail, sizeof(int));
            f.seekp(HEADER_SIZE + tail * MSG_LEN, ios::beg);
            f.write(message, MSG_LEN);
            tail = (tail + 1) % n;
            f.seekp(sizeof(int), ios::beg);
            f.write((char*)&tail, sizeof(int));
            f.close();

            ReleaseMutex(hMutex);
            ReleaseSemaphore(hFull, 1, NULL);

            cout << "Message sent" << endl;
        }
        else if (command == 2) {
            break;
        }
        else {
            cout << "Wrong command" << endl;
        }
    }

    CloseHandle(hMutex);
    CloseHandle(hEmpty);
    CloseHandle(hFull);
    CloseHandle(hReady);

    return 0;
}
