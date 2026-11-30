// ============================================================
// BabyDuck - Memoria de ejecucion (Etapa 5)
//
// Al compilar, cada variable, temporal y constante recibio una
// DIRECCION VIRTUAL (la reparte memoria.hpp). Al ejecutar, esta clase
// guarda el VALOR que hay en cada direccion.
//
// Mapa de memoria:
//
//     Globales     1000 - 2999   una sola copia para todo el programa
//     Locales      3000 - 4999   una copia por cada llamada (en su Marco)
//     Temporales   5000 - 6999   una copia por cada llamada (en su Marco)
//     Constantes   7000 - 9999   una sola copia, se cargan antes de empezar
//
// La direccion sirve de indice. Con dos cuentas se sabe donde esta el valor:
//
//     bloque   = (direccion - 1000) / 1000     que segmento y que tipo
//     posicion = (direccion - 1000) % 1000     que casilla dentro del bloque
//
// Ejemplo: 4002 -> bloque 3 (local float), posicion 2
//          -> es la casilla flotantes[2] de las locales del marco actual.
//
// Cada llamada a una funcion tiene su propio Marco (sus locales y sus
// temporales). Los marcos se guardan en una pila: asi la recursion
// funciona, porque cada llamada tiene sus propios valores.
//
// Quien usa esta clase: solo la maquina virtual (maquina_virtual.cpp).
// ============================================================
#ifndef MEMORIA_EJECUCION_HPP
#define MEMORIA_EJECUCION_HPP

#include <string>
#include <vector>
#include "objeto.hpp"   // ProgramaObjeto y FuncionObjeto: dicen cuanta memoria apartar

// Un grupo de casillas: las int en un vector y las float en otro.
// El constructor recibe cuantas casillas de cada tipo y las pone en 0.
struct Casillas {
    std::vector<int> enteros;        // casillas de las direcciones int
    std::vector<double> flotantes;   // casillas de las direcciones float

    Casillas(int numEnteros = 0, int numFlotantes = 0)
        : enteros(numEnteros, 0), flotantes(numFlotantes, 0.0) {}
};

// La memoria de UNA llamada a una funcion (registro de activacion)
struct Marco {
    Casillas locales;      // parametros y variables locales (3000 - 4999)
    Casillas temporales;   // resultados intermedios (5000 - 6999)
    int regreso = 0;       // cuadruplo al que se regresa cuando termina
};

// Limite de llamadas una dentro de otra (detecta la recursion sin fin)
const int MAX_MARCOS = 10000;

class MemoriaEjecucion {
public:
    // Prepara la memoria antes de ejecutar: aparta las globales, carga las
    // constantes y crea el marco de main. La llama el constructor de la
    // maquina virtual.
    void iniciar(const ProgramaObjeto& programa);

    // Valor guardado en una direccion (int o float; un int cabe en un double)
    double leer(int direccion);
    // Guarda un valor en una direccion. Si la direccion es int, se le
    // quitan los decimales (asi 7 / 2 da 3).
    void escribir(int direccion, double valor);
    // Texto de un letrero (direcciones 9000 - 9999)
    const std::string& letrero(int direccion) const;

    // ----- Llamadas a funcion (una por cada cuadruplo de la llamada) -----
    // era:     crea el marco de la funcion. Todavia no es el actual.
    void apartarMarco(const FuncionObjeto& funcion);
    // param:   guarda un argumento en un parametro del marco apartado
    void escribirParametro(int direccion, double valor);
    // gosub:   el marco apartado se vuelve el actual
    void activarMarco(int regreso);
    // endfunc: quita el marco actual y dice a que cuadruplo regresar
    int quitarMarco();

    // true si la direccion guarda un int / un letrero.
    // Son static porque solo hacen cuentas con el numero de la direccion.
    static bool esEntera(int direccion);
    static bool esLetrero(int direccion);

private:
    Casillas globales;                   // direcciones 1000 - 2999
    Casillas constantes;                 // direcciones 7000 - 8999
    std::vector<std::string> letreros;   // direcciones 9000 - 9999

    // Pila de marcos: el ultimo es el de la funcion que se esta ejecutando
    // y el primero es el de main. Es un vector usado como pila (solo se
    // agrega y se quita al final) porque hay que leer y escribir en el
    // tope sin sacarlo, y Stack.h solo regresa copias.
    std::vector<Marco> pilaMarcos;
    // Marcos creados con "era" que todavia esperan su "gosub". Es una pila
    // porque un argumento puede ser otra llamada: f(g(1)).
    std::vector<Marco> marcosApartados;

    // Ayudas internas (explicadas en memoria_ejecucion.cpp)
    Casillas& casillasDe(int direccion, Marco& marco);
    int& casillaEntera(int direccion, Marco& marco);
    double& casillaFlotante(int direccion, Marco& marco);
    void escribirEn(Marco& marco, int direccion, double valor);
};

// Reporta un error que ocurre al ejecutar (division entre cero, etc.)
// y termina el programa con codigo 3. [[noreturn]] le avisa al
// compilador de C++ que esta funcion nunca regresa.
[[noreturn]] void errorDeEjecucion(const std::string& mensaje);

#endif
