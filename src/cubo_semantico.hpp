// ============================================================
// BabyDuck - Cubo semantico
// Dice que tipo resulta de combinar dos operandos con un operador.
// Ejemplos: int + float -> float,  int >= int -> int,  int = float -> error
//
// Quien lo usa: el generador de cuadruplos (cuadruplos.cpp).
//   - generarOperacion: para saber el tipo del temporal de resultado
//   - noSePuedeAsignar: para validar asignaciones, argumentos y return
//   - generarNegativo:  para el signo "-" delante de un valor
// ============================================================
#ifndef CUBO_SEMANTICO_HPP
#define CUBO_SEMANTICO_HPP

#include "tipos.hpp"   // enum Tipo

// Operadores de BabyDuck (el orden es el indice en el cubo:
// SUMA = 0, RESTA = 1, ... ASIGNA = 10)
enum class Operador { SUMA, RESTA, MULTIPLICACION, DIVISION,
                      MAYOR, MENOR, DIFERENTE, IGUAL, MENOR_IGUAL, MAYOR_IGUAL,
                      ASIGNA };

// "namespace cubo" agrupa las funciones: se llaman como cubo::resultado(...)
namespace cubo {

// Tipo de "izq op der", o Tipo::ERROR si la combinacion no es valida.
// En ASIGNA, izq es la variable que recibe y der es la expresion.
Tipo resultado(Operador op, Tipo izq, Tipo der);

// Tipo de un signo delante de un valor: +x o -x
Tipo resultadoUnario(Operador op, Tipo operando);

// Imprime el cubo completo (modo --cubo, lo llama main.cpp)
void imprimir();

}

#endif
