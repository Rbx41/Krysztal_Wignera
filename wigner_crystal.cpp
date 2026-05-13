#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>

using namespace std;

// Suma sił w osi X
double SumX(int i, double state[][4], int N) {
    double Sum = 0;
    for (int j = 0; j < N; j++) {
        if (i == j) continue; // Pomijamy oddziaływanie cząstki samej ze sobą
        
        double dx = state[i][0] - state[j][0];
        double dy = state[i][2] - state[j][2];
        double dist_sq = dx * dx + dy * dy; // Optymalizacja: dx*dx zamiast pow(dx, 2)
        
        Sum += dx / pow(dist_sq, 1.5);
    }
    return Sum;
}

// Suma sił w osi Y
double SumY(int i, double state[][4], int N) {
    double Sum = 0;
    for (int j = 0; j < N; j++) {
        if (i == j) continue;
        
        double dx = state[i][0] - state[j][0];
        double dy = state[i][2] - state[j][2];
        double dist_sq = dx * dx + dy * dy;
        
        Sum += dy / pow(dist_sq, 1.5); 
    }
    return Sum;
}

// Energia potencjalna odpychania kulombowskiego
double CoulombE(double y[][4], int N) {
    double Sum = 0;
    for (int i = 0; i < N - 1; i++) {
        for (int j = i + 1; j < N; j++) {
            double dx = y[j][0] - y[i][0];
            double dy = y[j][2] - y[i][2];
            Sum += 1.0 / sqrt(dx * dx + dy * dy); 
        }
    }
    return Sum;
}

// Całkowita energia układu (Kinetyczna + Pułapka + Kulomb)
double E(double y[][4], int N) {
    double Sum1 = 0;
    double Sum2 = 0;
    double Sum3 = 0;

    for (int i = 0; i < N; i++) {
        Sum1 += 0.5 * (y[i][1] * y[i][1] + y[i][3] * y[i][3]); // Kinetyczna
        Sum2 += 0.5 * (y[i][0] * y[i][0] + y[i][2] * y[i][2]); // Potencjał pułapki harmonicznej
    }
    Sum3 = CoulombE(y, N);

    return (Sum1 + Sum2 + Sum3);
}

// Funkcja obliczająca pochodne (równania ruchu)
void dydx(int i, int N, double state[][4], double output[]) {
    double gamma = 0.5; 
    
    // Prędkość w X
    output[0] = state[i][1];
    // Przyspieszenie w X = -tłumienie - pułapka + oddziaływanie
    output[1] = -gamma * state[i][1] - state[i][0] + SumX(i, state, N);

    // Prędkość w Y
    output[2] = state[i][3];
    // Przyspieszenie w Y = -tłumienie - pułapka + oddziaływanie
    output[3] = -gamma * state[i][3] - state[i][2] + SumY(i, state, N);
}


void rungeKutta(double t0, int steps, int N, double h, double y[][4]) {
    const int lr = 4;
    
   
    vector<vector<double>> k1(N, vector<double>(lr));
    vector<vector<double>> k2(N, vector<double>(lr));
    vector<vector<double>> k3(N, vector<double>(lr));
    vector<vector<double>> k4(N, vector<double>(lr));
    
    double y_temp[N][4]; // Tablica robocza dla stanów pośrednich

    ofstream fout("wigner_crystal_data.txt");

    for (int step = 0; step < steps; step++) {
        
        // 1. Oblicz k1 dla wszystkich cząstek
        for (int i = 0; i < N; i++) dydx(i, N, y, k1[i].data());
        
        for (int i = 0; i < N; i++) 
            for (int j = 0; j < lr; j++) 
                y_temp[i][j] = y[i][j] + 0.5 * k1[i][j] * h;

        // 2. Oblicz k2 dla wszystkich cząstek (na podstawie y_temp)
        for (int i = 0; i < N; i++) dydx(i, N, y_temp, k2[i].data());
        
        for (int i = 0; i < N; i++) 
            for (int j = 0; j < lr; j++) 
                y_temp[i][j] = y[i][j] + 0.5 * k2[i][j] * h;

        // 3. Oblicz k3 dla wszystkich cząstek (na podstawie nowego y_temp)
        for (int i = 0; i < N; i++) dydx(i, N, y_temp, k3[i].data());
        
        for (int i = 0; i < N; i++) 
            for (int j = 0; j < lr; j++) 
                y_temp[i][j] = y[i][j] + k3[i][j] * h;

        // 4. Oblicz k4 dla wszystkich cząstek
        for (int i = 0; i < N; i++) dydx(i, N, y_temp, k4[i].data());

        // 5. Zaktualizuj główny stan 'y' dla wszystkich cząstek
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < lr; j++) {
                y[i][j] += (h / 6.0) * (k1[i][j] + 2 * k2[i][j] + 2 * k3[i][j] + k4[i][j]);
            }
        }

        if (step % 100 == 0) {
            // Zapisujemy pozycję X i Y każdej cząstki w jednej linii oddzielone tabulatorem
            for(int i = 0; i < N; i++) {
                fout << y[i][0] << "\t" << y[i][2] << "\t";
            }
            fout << "\n"; // Znak nowej linii - koniec klatki
        }

        // Zapisuj dane co 100 kroków, by nie tworzyć gigantycznego pliku tekstowego
        if (step % 100 == 0) {
            fout << E(y, N) << '\t' << t0 << "\n";
        }
        
        t0 += h;
    }
}

// Losowanie punktów początkowych (ciągłe rozkłady prawdopodobieństwa)
void generate_points(double y[][4], int N, float min, float max) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < 4; j++) {
            if (j == 0 || j == 2) {
                // Pozycje x i y losowane w zadanym zakresie
                y[i][j] = min + (max - min) * ((double)rand() / RAND_MAX);
            } else {
                // Początkowe prędkości vx i vy ustawione na 0
                y[i][j] = 0.0; 
            }
        }
    }
}

int main() {
    // Ustawienia symulacji
    double t0 = 0.0;                // Początkowy czas
    double h = 0.005;               // Krok całkowania
    int steps = 10000;             // Liczba kroków
    const int N = 10;               // Liczba cząstek
    
    srand(time(0));

    // Inicjalizacja tablicy stanów (x, vx, y, vy)
    double y0[N][4];
    
    // Generowanie punktów (x i y w przedziale od -5 do 5)
    generate_points(y0, N, -5.0, 5.0); 

    cout << "Rozpoczynam symulacje..." << endl;
    rungeKutta(t0, steps, N, h, y0);
    cout << "Zakonczono! Wyniki energii zapisano do pliku." << endl;

    return 0;
}