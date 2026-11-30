#include "maquina_virtual.hpp"
#include <cstdio>
#include <cstring>     // strpbrk
#include <stdexcept>   // std::exception

// Las partes del cuadruplo son texto: "1000" -> 1000.
// std::stoi falla si el texto no es un numero. Eso solo pasa si el
// archivo objeto no lo genero el compilador (se modifico a mano).
static int numero(const std::string& texto) {
    try {
        return std::stoi(texto);
    } catch (const std::exception&) {
        errorDeEjecucion("se esperaba un numero en el cuadruplo y llego '" + texto + "'");
    }
}

// El constructor guarda el programa y deja lista la memoria:
// globales, constantes y el marco de main (memoria_ejecucion.cpp: iniciar)
MaquinaVirtual::MaquinaVirtual(const ProgramaObjeto& programa) : programa(programa) {
    memoria.iniciar(programa);
}

// El ciclo principal. Los cuadruplos se numeran desde 1 y el vector desde 0,
// por eso el cuadruplo "actual" esta en la posicion actual - 1.
void MaquinaVirtual::ejecutar() {
    const std::vector<Cuadruplo>& fila = programa.cuadruplos;

    while (true) {
        // Un salto fuera de la fila solo pasa con un archivo objeto modificado
        if (actual < 1 || actual > static_cast<int>(fila.size())) {
            errorDeEjecucion("el cuadruplo " + std::to_string(actual) + " no existe");
        }
        // Referencias: c y op son el cuadruplo y su operador tal como estan
        // en la fila. No se copian en cada vuelta del ciclo.
        const Cuadruplo& c = fila[actual - 1];   // el cuadruplo que toca
        const std::string& op = c.operador;      // su codigo de operacion

        if (op == "end") {
            return;                              // fin del programa
        } else if (op == "goto") {
            actual = numero(c.resultado);        // salta siempre
        } else if (op == "gotof") {
            // La condicion vale 0 cuando es falsa: entonces salta.
            // Si es verdadera, sigue con el cuadruplo de abajo.
            bool falsa = memoria.leer(numero(c.izquierdo)) == 0;
            actual = falsa ? numero(c.resultado) : actual + 1;
        } else if (op == "era") {
            llamar(c);                           // crea el marco de la funcion
            actual++;
        } else if (op == "param") {
            // El argumento se lee del marco actual y se guarda en el nuevo
            memoria.escribirParametro(numero(c.resultado), memoria.leer(numero(c.izquierdo)));
            actual++;
        } else if (op == "gosub") {
            // Al terminar la funcion se regresa al cuadruplo que sigue (actual + 1)
            memoria.activarMarco(actual + 1);
            actual = numero(c.resultado);        // salta al inicio de la funcion
        } else if (op == "return") {
            // El valor se deja en la direccion global de la funcion
            // (dirRetorno, la reparte semantica.cpp: iniciarFuncion)
            memoria.escribir(numero(c.resultado), memoria.leer(numero(c.izquierdo)));
            regresar();
        } else if (op == "endfunc") {
            regresar();
        } else if (op == "print") {
            imprimir(c);
            actual++;
        } else if (op == "read") {
            leer(c);
            actual++;
        } else if (op == "=") {
            // Asignacion: copia el valor del izquierdo a la direccion resultado
            memoria.escribir(numero(c.resultado), memoria.leer(numero(c.izquierdo)));
            actual++;
        } else {
            operar(c);                           // + - * / > < != == <= >=
            actual++;
        }
    }
}

// Operaciones con dos operandos: (op, izquierdo, derecho, resultado)
void MaquinaVirtual::operar(const Cuadruplo& c) {
    double a = memoria.leer(numero(c.izquierdo));   // valor del operando izquierdo
    double b = memoria.leer(numero(c.derecho));     // valor del operando derecho
    const std::string& op = c.operador;
    double resultado = 0;

    if (op == "+")       resultado = a + b;
    else if (op == "-")  resultado = a - b;
    else if (op == "*")  resultado = a * b;
    else if (op == "/") {
        if (b == 0) errorDeEjecucion("division entre cero");
        resultado = a / b;
    }
    else if (op == ">")  resultado = a > b ? 1 : 0;    // 1 = verdadero, 0 = falso
    else if (op == "<")  resultado = a < b ? 1 : 0;
    else if (op == "!=") resultado = a != b ? 1 : 0;
    else if (op == "==") resultado = a == b ? 1 : 0;
    else if (op == "<=") resultado = a <= b ? 1 : 0;
    else if (op == ">=") resultado = a >= b ? 1 : 0;
    else errorDeEjecucion("codigo de operacion desconocido: " + op);

    // Si el resultado es int, escribir le quita los decimales (7 / 2 = 3).
    // El tipo lo decidio el cubo semantico al compilar: por eso el
    // temporal de resultado quedo en un bloque int o en uno float.
    memoria.escribir(numero(c.resultado), resultado);
}

// print: cada valor o letrero sale en su propio renglon.
// La direccion dice que es: letrero (9000...), int o float.
void MaquinaVirtual::imprimir(const Cuadruplo& c) {
    int direccion = numero(c.resultado);
    if (MemoriaEjecucion::esLetrero(direccion)) {
        printf("%s\n", memoria.letrero(direccion).c_str());
    } else if (MemoriaEjecucion::esEntera(direccion)) {
        printf("%d\n", static_cast<int>(memoria.leer(direccion)));
    } else {
        // Un float siempre se muestra con punto decimal: 2.0 y no 2.
        // %g escribe "2" para el 2.0, asi que se le agrega ".0" cuando
        // el texto no trae punto, exponente (1e+20), inf ni nan.
        char texto[64];
        snprintf(texto, sizeof(texto), "%g", memoria.leer(direccion));
        bool tienePunto = strpbrk(texto, ".en") != nullptr;
        printf(tienePunto ? "%s\n" : "%s.0\n", texto);
    }
}

// read: lee un numero de la entrada y lo guarda en la variable
void MaquinaVirtual::leer(const Cuadruplo& c) {
    fflush(stdout);   // que se vea lo impreso antes de esperar la entrada
    double valor = 0;
    if (scanf("%lf", &valor) != 1) {   // scanf regresa cuantos datos pudo leer
        errorDeEjecucion("read esperaba un numero");
    }
    // Si la variable es int, escribir le quita los decimales
    memoria.escribir(numero(c.resultado), valor);
}

// era: busca la funcion en el objeto para saber cuanta memoria necesita
void MaquinaVirtual::llamar(const Cuadruplo& c) {
    const FuncionObjeto* funcion = programa.buscarFuncion(c.resultado);
    if (funcion == nullptr) errorDeEjecucion("la funcion '" + c.resultado + "' no existe");
    // buscarFuncion regresa un puntero y apartarMarco pide una referencia:
    // "*funcion" es "el dato al que apunta el puntero".
    memoria.apartarMarco(*funcion);
}

// Fin de una funcion (return o endfunc): se quita su marco y se continua
// en el cuadruplo que sigue a la llamada (lo guardo el gosub)
void MaquinaVirtual::regresar() {
    actual = memoria.quitarMarco();
}
