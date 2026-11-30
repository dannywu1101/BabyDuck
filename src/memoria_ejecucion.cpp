#include "memoria_ejecucion.hpp"
#include <climits>   // INT_MAX e INT_MIN: el int mas grande y el mas chico
#include <cstdio>
#include <cstdlib>   // exit y strtod

// Un error al ejecutar no se puede recuperar: se avisa y se termina.
// La llaman esta memoria y la maquina virtual (maquina_virtual.cpp).
void errorDeEjecucion(const std::string& mensaje) {
    fflush(stdout);   // primero sale lo que el programa ya habia impreso
    fprintf(stderr, "Error de ejecucion: %s\n", mensaje.c_str());
    exit(3);          // codigo 3 = error de ejecucion (ver main.cpp)
}

// ---------- De la direccion a la casilla ----------
// DIRECCION_BASE (1000), TAMANO_BLOQUE (1000) y NUM_BLOQUES (9) son las
// mismas constantes que uso el compilador para repartir (memoria.hpp).
// Por eso lo que el compilador repartio y lo que aqui se busca coinciden.

// Bloque de la direccion. Los bloques van en el mismo orden que al compilar:
//   0 global int    1 global float    2 local int      3 local float
//   4 temporal int  5 temporal float  6 constante int  7 constante float
//   8 letreros
// Ejemplo: 4002 -> (4002 - 1000) / 1000 = 3
static int bloqueDe(int direccion) {
    return (direccion - DIRECCION_BASE) / TAMANO_BLOQUE;
}

// Casilla dentro de su bloque. Ejemplo: 4002 -> (4002 - 1000) % 1000 = 2
static int posicionDe(int direccion) {
    return (direccion - DIRECCION_BASE) % TAMANO_BLOQUE;
}

// Los letreros estan en el ultimo bloque (el 8)
static const int BLOQUE_LETREROS = NUM_BLOQUES - 1;

bool MemoriaEjecucion::esLetrero(int direccion) {
    return bloqueDe(direccion) == BLOQUE_LETREROS;
}

// Los bloques pares (0, 2, 4, 6) son int y los nones (1, 3, 5, 7) float
bool MemoriaEjecucion::esEntera(int direccion) {
    return !esLetrero(direccion) && bloqueDe(direccion) % 2 == 0;
}

// El segmento dice en cual grupo de casillas esta la direccion.
// Cada segmento ocupa 2 bloques (int y float), por eso bloque / 2 da el
// segmento: 0 global, 1 local, 2 temporal, 3 constante. Es el mismo
// orden del enum Segmento de memoria.hpp.
// Las locales y los temporales se buscan en el marco que se recibe.
Casillas& MemoriaEjecucion::casillasDe(int direccion, Marco& marco) {
    switch (static_cast<Segmento>(bloqueDe(direccion) / 2)) {
        case Segmento::GLOBAL:   return globales;
        case Segmento::LOCAL:    return marco.locales;
        case Segmento::TEMPORAL: return marco.temporales;
        default:                 return constantes;
    }
}

// Las dos funciones que siguen regresan la casilla de una direccion
// (una referencia: se puede leer y tambien modificar).
// Nunca deberian fallar: si fallan, la direccion no la genero el
// compilador (por ejemplo, un archivo objeto modificado a mano).
// Regresa "int&": una referencia a la casilla misma, no una copia de su
// valor. Por eso se puede escribir  casillaEntera(...) = 5;  y el 5 queda
// guardado en la memoria (ver escribirEn mas abajo).
int& MemoriaEjecucion::casillaEntera(int direccion, Marco& marco) {
    std::vector<int>& casillas = casillasDe(direccion, marco).enteros;   // el vector correcto
    int posicion = posicionDe(direccion);                                // el indice
    if (posicion >= static_cast<int>(casillas.size())) {
        errorDeEjecucion("la direccion " + std::to_string(direccion) + " no existe");
    }
    return casillas[posicion];
}

double& MemoriaEjecucion::casillaFlotante(int direccion, Marco& marco) {
    std::vector<double>& casillas = casillasDe(direccion, marco).flotantes;
    int posicion = posicionDe(direccion);
    if (posicion >= static_cast<int>(casillas.size())) {
        errorDeEjecucion("la direccion " + std::to_string(direccion) + " no existe");
    }
    return casillas[posicion];
}

// ---------- Leer y escribir ----------

// pilaMarcos.back() es el marco del tope: el de la funcion que se ejecuta
double MemoriaEjecucion::leer(int direccion) {
    // Referencia al marco del tope: se lee directo de el, sin copiarlo
    Marco& actual = pilaMarcos.back();
    if (esEntera(direccion)) return casillaEntera(direccion, actual);
    return casillaFlotante(direccion, actual);
}

void MemoriaEjecucion::escribir(int direccion, double valor) {
    escribirEn(pilaMarcos.back(), direccion, valor);
}

// Escribe en el marco que se le diga. Lo normal es el marco actual
// (escribir), pero "param" escribe en el marco nuevo (escribirParametro).
// "Marco& marco" sin const: lo que se escribe queda en el marco original.
void MemoriaEjecucion::escribirEn(Marco& marco, int direccion, double valor) {
    if (!esEntera(direccion)) {
        casillaFlotante(direccion, marco) = valor;   // un float se guarda tal cual
        return;
    }
    // Un int tiene limite: una operacion muy grande no se puede guardar
    if (valor > INT_MAX || valor < INT_MIN) {
        errorDeEjecucion("el resultado no cabe en un int");
    }
    casillaEntera(direccion, marco) = static_cast<int>(valor);   // quita los decimales
}

const std::string& MemoriaEjecucion::letrero(int direccion) const {
    int posicion = posicionDe(direccion);
    if (posicion >= static_cast<int>(letreros.size())) {
        errorDeEjecucion("el letrero " + std::to_string(direccion) + " no existe");
    }
    return letreros[posicion];
}

// ---------- Inicio ----------

void MemoriaEjecucion::iniciar(const ProgramaObjeto& programa) {
    // La primera funcion del objeto es el programa (ver objeto.hpp)
    const FuncionObjeto& principal = programa.funciones[0];

    // Globales: las variables globales y el valor de regreso de cada funcion
    globales = Casillas(principal.variablesInt, principal.variablesFloat);

    // main no tiene locales, solo temporales. Su marco es el fondo de la pila.
    Marco marcoMain;
    marcoMain.temporales = Casillas(principal.temporalesInt, principal.temporalesFloat);
    pilaMarcos.push_back(marcoMain);

    // Constantes, paso 1: contar cuantas hay de cada tipo para apartar las casillas.
    // El tipo es el texto que puso memoria.cpp: "int", "float" o "letrero".
    int numEnteras = 0, numFlotantes = 0;
    for (const Memoria::Constante& c : programa.constantes) {
        if (c.tipo == "int") numEnteras++;
        if (c.tipo == "float") numFlotantes++;
    }
    constantes = Casillas(numEnteras, numFlotantes);

    // Constantes, paso 2: guardar cada una en la casilla de su direccion
    for (const Memoria::Constante& c : programa.constantes) {
        if (esLetrero(c.direccion)) {
            // Se guarda sin las comillas: "hola" -> hola.
            // Los letreros vienen en orden de direccion (9000, 9001, ...).
            if (c.texto.size() < 2) errorDeEjecucion("letrero invalido en el archivo objeto");
            letreros.push_back(c.texto.substr(1, c.texto.size() - 2));
        } else {
            double valor = strtod(c.texto.c_str(), nullptr);   // texto "3.14" -> numero 3.14
            if (esEntera(c.direccion) && valor > INT_MAX) {
                errorDeEjecucion("la constante " + c.texto + " no cabe en un int");
            }
            escribir(c.direccion, valor);
        }
    }
}

// ---------- Llamadas a funcion ----------

// era: la funcion dice cuantas casillas de cada tipo necesita
// (sus recursos, que conto el compilador en semantica.cpp: guardarMemoria)
void MemoriaEjecucion::apartarMarco(const FuncionObjeto& funcion) {
    Marco marco;
    marco.locales = Casillas(funcion.variablesInt, funcion.variablesFloat);
    marco.temporales = Casillas(funcion.temporalesInt, funcion.temporalesFloat);
    marcosApartados.push_back(marco);
}

// param: el parametro vive en el marco nuevo, no en el actual
void MemoriaEjecucion::escribirParametro(int direccion, double valor) {
    if (marcosApartados.empty()) errorDeEjecucion("param sin un era antes");
    escribirEn(marcosApartados.back(), direccion, valor);
}

// gosub: el marco pasa de "apartado" a la pila de marcos
void MemoriaEjecucion::activarMarco(int regreso) {
    if (marcosApartados.empty()) errorDeEjecucion("gosub sin un era antes");
    if (static_cast<int>(pilaMarcos.size()) == MAX_MARCOS) {
        errorDeEjecucion("demasiadas llamadas una dentro de otra (recursion sin fin?)");
    }
    marcosApartados.back().regreso = regreso;       // a donde volver al terminar
    pilaMarcos.push_back(marcosApartados.back());   // ahora es el marco actual
    marcosApartados.pop_back();                     // ya no esta apartado
}

// endfunc: la memoria de la llamada desaparece
int MemoriaEjecucion::quitarMarco() {
    // El marco de main (el fondo de la pila) no se puede quitar
    if (pilaMarcos.size() < 2) errorDeEjecucion("endfunc fuera de una funcion");
    int regreso = pilaMarcos.back().regreso;
    pilaMarcos.pop_back();
    return regreso;
}
