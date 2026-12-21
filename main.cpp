/************************************************************
 *            КАФЕДРА № 304 1 КУРС                          *
 *__________________________________________________________*
 *                                                          *
 * Project Type : Win32 Console Application                 *
 * Project Name : Coursework_Var3                           *
 * File Name    : main.cpp                                  *
 * Language     : C++                                       *
 * Programmer(s): Захаров Н., Краснов.М, Поляруш К.         *
 * Modified By  : _                                         *
 * Lit source   : _                                         *
 * Created      : 19/11/26                                  *
 * Last Revision: 15/12/26                                  *
 * Comment(s)   : Исследование точности обнаружения протечки с помощью датчика расходы воды, вариант 3                *
 ************************************************************/

#include <iostream> // для вывода в консоль (cout) и ввода (cin)
#include <iomanip>  // для ровной таблицы (setw, setprecision)
#include <cstdlib>  // для rand() и srand()
#include <ctime>    // для time(0), чтобы числа каждый раз были разные
#ifdef _WIN32
#include <windows.h> // для настройки русского языка в консоли
#endif
using namespace std;

// Прототипы наших функций
double getNoise(bool zeroNoise);
void runSingleExperiment(int interval, double threshold, bool zeroNoise,
                         int &falseAlarms, int &detected, int &delay);
void runSeries(int interval, double threshold, int numRuns, bool zeroNoise);

int main()
{
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    // Запускаем генератор случайных чисел от текущего времени
    srand((unsigned int)time(0));

    // Задаём наши варианты интервалов (мин) и порогов (л/мин) из условия
    int intervals[3] = {1, 5, 10};
    double thresholds[3] = {4.5, 5.5, 6.5};
    int choice = -1; // переменная для выбора пункта меню

    // Крутим меню, пока пользователь не введёт 0
    while (choice != 0)
    {
        cout << "\n=== МОДЕЛИРОВАНИЕ ДАТЧИКА РАСХОДА ВОДЫ ===" << endl;
        cout << "1. Контрольный пример (нулевая погрешность, 1 прогон)" << endl;
        cout << "2. Основное исследование (1000 экспериментов со случайной погрешностью)" << endl;
        cout << "0. Выход" << endl;
        cout << "Выберите пункт меню: ";

        // Если ввели буквы вместо числа — чистим поток ввода и просим заново
        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(10000, '\n');
            choice = -1;
            cout << "Ошибка ввода! Введите число от 0 до 2." << endl;
            continue;
        }

        // Если выбрали 1 или 2 — запускаем расчёты
        if (choice == 1 || choice == 2)
        {
            bool zeroNoise = (choice == 1);     // для 1-го пункта шум отключаем (true)
            int numRuns = zeroNoise ? 1 : 1000; // для проверки хватит 1 раза, для опыта — 1000

            // Рисуем шапку таблицы
            cout << "\n-----------------------------------------------------------------------------------" << endl;
            cout << "| Интервал(N) | Порог(T) | Ср. ложн. тревог | Доля обнаружений   | Ср. задержка(мин)|" << endl;
            cout << "-----------------------------------------------------------------------------------" << endl;

            // Перебираем все 9 комбинаций (3 интервала на 3 порога)
            for (int i = 0; i < 3; i++)
            {
                for (int j = 0; j < 3; j++)
                {
                    runSeries(intervals[i], thresholds[j], numRuns, zeroNoise);
                }
            }
            cout << "-----------------------------------------------------------------------------------" << endl;
        }
        else if (choice != 0)
        {
            cout << "Неверный пункт меню!" << endl;
        }
    }

    return 0;
}

// Считает случайную погрешность датчика от -1.0 до +1.0 с шагом 0.1
double getNoise(bool zeroNoise)
{
    if (zeroNoise)
    {
        return 0.0; // в контрольном примере погрешности нет
    }
    int step = rand() % 21;   // берём случайное целое число от 0 до 20 (всего 21 вариант)
    return -1.0 + step * 0.1; // переводим в дробь от -1.0 до +1.0
}

// Прогоняет один эксперимент (от 0 до 179 минуты)
// Результат записываем сразу в переменные falseAlarms, detected и delay по ссылке (&)
void runSingleExperiment(int interval, double threshold, bool zeroNoise,
                         int &falseAlarms, int &detected, int &delay)
{
    falseAlarms = 0; // обнуляем счётчики перед началом нового опыта
    detected = 0;
    delay = 0;

    // Идём по минутам от 0 до 179 с шагом interval (1, 5 или 10 мин)
    for (int minute = 0; minute < 180; minute += interval)
    {
        double realFlow = 4.0; // обычный расход воды
        if (minute >= 60)
        {
            realFlow = 6.0; // с 60-й минуты началась протечка (+2 л/мин)
        }

        // Датчик показывает реальный расход плюс случайный шум
        double measuredFlow = realFlow + getNoise(zeroNoise);

        // Проверяем срабатывание тревоги (1e-9 добавляем из-за неточности хранения double)
        if (measuredFlow + 1e-9 >= threshold)
        {
            if (minute < 60)
            {
                falseAlarms++; // сработало до протечки — записываем ложную тревогу
            }
            else
            {
                // сработало во время протечки: запоминаем только самый первый сигнал
                if (detected == 0)
                {
                    detected = 1;
                    delay = minute - 60; // считаем, сколько минут прошло с начала протечки
                }
            }
        }
    }
}

// Запускает серию из numRuns опытов для одной пары (интервал + порог) и печатает строку таблицы
void runSeries(int interval, double threshold, int numRuns, bool zeroNoise)
{
    long long totalFalseAlarms = 0; // сумма всех ложных тревог за серию
    int detectedCount = 0;          // в скольких опытах протечку всё-таки нашли
    long long totalDelay = 0;       // сумма всех задержек обнаружения

    // Повторяем эксперимент numRuns раз (1000 раз)
    for (int i = 0; i < numRuns; i++)
    {
        int falseAlarms = 0;
        int detected = 0;
        int delay = 0;

        runSingleExperiment(interval, threshold, zeroNoise, falseAlarms, detected, delay);

        totalFalseAlarms += falseAlarms; // копим ложные тревоги
        if (detected == 1)
        {
            detectedCount++;     // считаем успешное обнаружение
            totalDelay += delay; // прибавляем задержку только если протечку нашли
        }
    }

    // Считаем средние значения по итогам серии
    double avgFalseAlarms = (double)totalFalseAlarms / numRuns;
    double detectionRate = (double)detectedCount / numRuns;
    double avgDelay = 0.0;
    if (detectedCount > 0)
    {
        avgDelay = (double)totalDelay / detectedCount; // делим только на число найденных протечек
    }

    // Выводим готовую строчку таблицы с выравниванием по столбцам
    cout << "| " << setw(11) << interval << " | "
         << setw(8) << fixed << setprecision(1) << threshold << " | "
         << setw(16) << setprecision(3) << avgFalseAlarms << " | "
         << setw(18) << setprecision(3) << detectionRate << " | ";

    if (detectedCount > 0)
    {
        cout << setw(16) << setprecision(2) << avgDelay << " |" << endl;
    }
    else
    {
        cout << setw(16) << "нет обнаруж." << " |" << endl;
    }
}