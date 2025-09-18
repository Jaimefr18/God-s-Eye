#include <iostream>
using namespace std;

int CalcularFatorial();

int main() {
    int resultado = CalcularFatorial();
    if (resultado != -1) {
        cout << "O fatorial é: " << resultado << endl;
    }
    return 0;
}

int CalcularFatorial() {
    int numeroDigitado;
    
    cout << "Digite um numero para calcular o fatorial: ";
    cin >> numeroDigitado;
    
    if (numeroDigitado < 0) {
        cout << "Fatorial de numero negativo não existe" << endl;
        return -1;
    }
    
    if (numeroDigitado == 0) {
        cout << "O fatorial de 0 é 1" << endl;
        return 1;
    }
    
    int fatorial = 1;
    for (int i = 1; i <= numeroDigitado; i++) {
        fatorial *= i;
    }
    
    return fatorial;
}