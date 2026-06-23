#include <iostream>
#include <memory.h>
#include <Windows.h>
#include "MemEx.h"
#include <vector>
#include <string>

using namespace std;

// Вспомогательная функция для обхода цепочки 32-битных указателей через MemEx
DWORD64 ResolvePointerChain(MemEx& mem, DWORD64 startAddress, const vector<uint32_t>& offsets) {
    DWORD64 currentAddr = startAddress;
    for (size_t i = 0; i < offsets.size(); ++i) {
        DWORD32 pointerValue = mem.Read<DWORD32>(currentAddr);
        if (pointerValue == 0) return 0; 
        currentAddr = static_cast<DWORD64>(pointerValue) + offsets[i];
    }
    return currentAddr;
}

int main() {
    setlocale(LC_ALL, "ru");
    MemEx mem;

    // === 1. Открываем процесс через MemEx ===
    if (!mem.Open(TEXT("hl.exe"))) {
        cout << "Процесс hl.exe не найден!" << endl;
        system("pause");
        return -1;
    }

    // === 2. Получаем базу модуля через MemEx ===
    DWORD64 base = mem.GetModuleBase(TEXT("hw.dll"));
    if (!base) {
        cout << "Модуль hw.dll не найден!" << endl;
        system("pause");
        return -1;
    }

    // === 3. Цепочки смещений ===
    DWORD Offset = 0x00DD6C04;
    vector<uint32_t> offsetsX = { 0x20, 0xC0, 0x58, 0x58, 0xB84 };
    vector<uint32_t> offsetsY = { 0x20, 0xC0, 0x58, 0x58, 0xB88 };
    vector<uint32_t> offsetsZ = { 0x20, 0xC0, 0x58, 0x58, 0xB8C };

    // === 4. Вычисляем финальные адреса ===
    DWORD64 finalAddressX = ResolvePointerChain(mem, base + Offset, offsetsX);
    DWORD64 finalAddressY = ResolvePointerChain(mem, base + Offset, offsetsY);
    DWORD64 finalAddressZ = ResolvePointerChain(mem, base + Offset, offsetsZ);

    if (!finalAddressX || !finalAddressY || !finalAddressZ) {
        cout << "Ошибка вычисления указателей! Перезапустите игру или обновите смещения." << endl;
        system("pause");
        return -1;
    }

    cout << "Адрес X: 0x" << hex << finalAddressX << dec << endl;
    cout << "Адрес Y: 0x" << hex << finalAddressY << dec << endl;
    cout << "Адрес Z: 0x" << hex << finalAddressZ << dec << endl;

    // === 5. Главный цикл меню ===
    int choice;
    while (true) {
        cout << "\nЧто хотите сделать?" << endl;
        cout << "1 - Выставить свои координаты" << endl;
        cout << "2 - Полет" << endl;
        cout << "3 - Просмотр координат (обновляется)" << endl;
        cout << "4 - Выйти" << endl;
        cout << "Выбор: ";
        cin >> choice;
        system("cls");

        if (choice == 1) {
            float x, y, z;
            cout << "Введите X: "; cin >> x;
            cout << "Введите Y: "; cin >> y;
            cout << "Введите Z: "; cin >> z;

            mem.Write<float>(finalAddressX, x);
            mem.Write<float>(finalAddressY, y);
            mem.Write<float>(finalAddressZ, z);
            cout << "Координаты изменены!" << endl;
        }
        else if (choice == 2) {
            bool flyhack = false;

            cout << "flychack запущен." << endl;
            cout << "WASD - движение, Пробел - вверх, Левый Ctrl - вниз." << endl;
            cout << "Нажмите Enter, чтобы выйти обратно в меню." << endl;

            while (!(GetAsyncKeyState(VK_RETURN) & 0x8000)) {

                if (GetAsyncKeyState(VK_F1) & 1) {
                    flyhack = !flyhack;
                }

                if (flyhack) {
                    if (GetAsyncKeyState('W') & 0x8000) {
                        float y = mem.Read<float>(finalAddressY);
                        mem.Write<float>(finalAddressY, y + 2.0f);
                    }
                    if (GetAsyncKeyState('S') & 0x8000) {
                        float y = mem.Read<float>(finalAddressY);
                        mem.Write<float>(finalAddressY, y - 2.0f);
                    }
                    if (GetAsyncKeyState('D') & 0x8000) {
                        float x = mem.Read<float>(finalAddressX);
                        mem.Write<float>(finalAddressX, x + 2.0f);
                    }
                    if (GetAsyncKeyState('A') & 0x8000) {
                        float x = mem.Read<float>(finalAddressX);
                        mem.Write<float>(finalAddressX, x - 2.0f);
                    }
                    if (GetAsyncKeyState(VK_SPACE) & 0x8000) {
                        float z = mem.Read<float>(finalAddressZ);
                        mem.Write<float>(finalAddressZ, z + 2.0f);
                    }
                    if (GetAsyncKeyState(VK_LCONTROL) & 0x8000) {
                        float z = mem.Read<float>(finalAddressZ);
                        mem.Write<float>(finalAddressZ, z - 2.0f);
                    }
                    Sleep(10);
                }
                else {
                    Sleep(1);
                }
            }
        }
        else if (choice == 3) {
            cout << "Нажмите Ctrl+C или закройте консоль для выхода из просмотра." << endl;
            while (true) {
                float x = mem.Read<float>(finalAddressX);
                float y = mem.Read<float>(finalAddressY);
                float z = mem.Read<float>(finalAddressZ);
                cout << "\rX: " << x << "  Y: " << y << "  Z: " << z << flush;
                Sleep(50);
            }
        }
        else if (choice == 4) {
            break;
        }
        else {
            cout << "Неверный пункт!" << endl;
        }
    }

    return 0;
}