#include "cubo_semantico.hpp"
#include <cstdio>
#include <vector>

// Todo lo de este bloque solo se usa dentro de este archivo
// (un "namespace" sin nombre lo esconde de los demas archivos)
namespace {

// "constexpr" = valor fijo que se conoce desde que se compila
constexpr int NUM_OPERADORES = 11; // los 11 del enum Operador (cubo_semantico.hpp)
constexpr int NUM_OPERANDOS = 2;   // solo int y float pueden ser operandos

// Nombres cortos para que la tabla de abajo se lea facil
constexpr Tipo I = Tipo::ENTERO;
constexpr Tipo F = Tipo::FLOTANTE;
constexpr Tipo E = Tipo::ERROR;

// CUBO[operador][izq][der]. Indice de tipo: 0 = int, 1 = float.
// Cada bloque se lee como una tabla:   der: int  float
//                                   izq int  [ .    .  ]
//                                   izq float[ .    .  ]
// Ejemplo: CUBO[0][0][1] es "int + float" y vale F (float).
// El orden de los renglones es el del enum Operador.
constexpr Tipo CUBO[NUM_OPERADORES][NUM_OPERANDOS][NUM_OPERANDOS] = {
    /* +  */ { { I, F }, { F, F } },
    /* -  */ { { I, F }, { F, F } },
    /* *  */ { { I, F }, { F, F } },
    /* /  */ { { I, F }, { F, F } },
    /* >  */ { { I, I }, { I, I } },
    /* <  */ { { I, I }, { I, I } },
    /* != */ { { I, I }, { I, I } },
    /* == */ { { I, I }, { I, I } },
    /* <= */ { { I, I }, { I, I } },
    /* >= */ { { I, I }, { I, I } },
    /* =  */ { { I, E }, { F, F } },
};

// Solo int y float se pueden operar (void y error no)
bool esNumerico(Tipo tipo) { return tipo == Tipo::ENTERO || tipo == Tipo::FLOTANTE; }

// Posicion del tipo dentro del cubo: int = 0, float = 1
int indice(Tipo tipo) { return tipo == Tipo::ENTERO ? 0 : 1; }

// Texto de cada operador (para imprimir el cubo)
const char* simbolo(Operador op) {
    switch (op) {
        case Operador::SUMA:           return "+";
        case Operador::RESTA:          return "-";
        case Operador::MULTIPLICACION: return "*";
        case Operador::DIVISION:       return "/";
        case Operador::MAYOR:          return ">";
        case Operador::MENOR:          return "<";
        case Operador::DIFERENTE:      return "!=";
        case Operador::IGUAL:          return "==";
        case Operador::MENOR_IGUAL:    return "<=";
        case Operador::MAYOR_IGUAL:    return ">=";
        default:                       return "=";
    }
}

}

// Consulta el cubo. Un operando void o error no esta en la tabla: da error.
// La llama cuadruplos.cpp cada vez que genera una operacion.
Tipo cubo::resultado(Operador op, Tipo izq, Tipo der) {
    if (!esNumerico(izq) || !esNumerico(der)) return Tipo::ERROR;
    // static_cast<int>(op) convierte el operador a su numero (SUMA = 0, ...)
    return CUBO[static_cast<int>(op)][indice(izq)][indice(der)];
}

// El signo (+x o -x) solo aplica a int y float, y no cambia el tipo
Tipo cubo::resultadoUnario(Operador op, Tipo operando) {
    bool esSigno = op == Operador::SUMA || op == Operador::RESTA;
    return esSigno && esNumerico(operando) ? operando : Tipo::ERROR;
}

// Imprime todas las combinaciones del cubo, agrupadas por tipo de operador.
// No lee la tabla directo: llama a resultado(), asi lo que se imprime es
// exactamente lo que usa el compilador.
void cubo::imprimir() {
    // Un grupo de operadores con su titulo
    struct Grupo {
        const char* titulo;
        std::vector<Operador> operadores;
    };
    const Grupo grupos[] = {
        { "Aritmeticos",
          { Operador::SUMA, Operador::RESTA, Operador::MULTIPLICACION, Operador::DIVISION } },
        { "Relacionales (el int resultante vale 1 si es verdadero y 0 si es falso)",
          { Operador::MAYOR, Operador::MENOR, Operador::DIFERENTE,
            Operador::IGUAL, Operador::MENOR_IGUAL, Operador::MAYOR_IGUAL } },
        { "Asignacion (variable = expresion)",
          { Operador::ASIGNA } },
    };
    const Tipo operandos[] = { Tipo::ENTERO, Tipo::FLOTANTE };

    // Por cada grupo: cada operador con cada pareja de tipos (izq, der)
    printf("Cubo semantico de BabyDuck\n");
    printf("Formato: izquierdo operador derecho -> resultado\n");
    for (const Grupo& grupo : grupos) {
        printf("\n%s\n", grupo.titulo);
        for (Operador op : grupo.operadores)
            for (Tipo izq : operandos)
                for (Tipo der : operandos)
                    printf("  %-6s %-2s %-6s -> %s\n", nombreTipo(izq), simbolo(op),
                           nombreTipo(der), nombreTipo(resultado(op, izq, der)));
    }

    printf("\nSigno delante de un valor\n");
    for (Operador op : { Operador::SUMA, Operador::RESTA })
        for (Tipo tipo : operandos)
            printf("  %s%-6s -> %s\n", simbolo(op), nombreTipo(tipo),
                   nombreTipo(resultadoUnario(op, tipo)));

    printf("\nCualquier operacion con un operando void o error da error.\n");
}
