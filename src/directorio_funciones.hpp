// ============================================================
// BabyDuck - Directorio de Funciones
// Una entrada para el programa (guarda las variables globales)
// y una por cada funcion declarada.
//
// Quien lo usa:
//   - semantica.cpp lo llena (iniciarPrograma, iniciarFuncion) y lo
//     consulta (llamarFuncion, usarVariable).
//   - cuadruplos.cpp lee de cada funcion sus parametros, su inicio y
//     su direccion de regreso para generar era, param, gosub y return.
//   - objeto.cpp copia el inicio y la memoria de cada funcion al
//     archivo objeto, que es lo que usa la maquina virtual.
// ============================================================
#ifndef DIRECTORIO_FUNCIONES_HPP
#define DIRECTORIO_FUNCIONES_HPP

#include <string>
#include <vector>
#include "HashTable.h"            // tabla hash de la actividad previa
#include "tabla_variables.hpp"    // TablaVariables y enum Tipo

// Lo que se guarda de cada funcion (y del programa)
struct FuncInfo {
    std::string nombre;
    Tipo tipoRetorno;               // void, int o float
    bool esPrograma;                // true solo en la entrada del programa
    int linea;                      // linea donde se declaro
    std::vector<Tipo> parametros;   // firma: tipos de los parametros, en orden
    TablaVariables variables;       // parametros + locales (o las globales)

    // ----- Etapa 4: lo que se necesita para llamar a la funcion -----
    std::vector<int> dirParametros; // direccion de cada parametro, en orden
                                    // (la usa el cuadruplo param)
    int inicio = 0;                 // numero del cuadruplo donde empieza su codigo
                                    // (la usa el cuadruplo gosub)
    int dirRetorno = -1;            // direccion global donde deja el valor que regresa
                                    // (-1 si es void o es el programa)
    // Memoria que ocupa: cuantas variables y temporales de cada tipo.
    // En el programa, "variables" son las globales y los temporales son los de main.
    // Con estos numeros la maquina virtual sabe cuanta memoria apartar (era).
    int variablesInt = 0, variablesFloat = 0;
    int temporalesInt = 0, temporalesFloat = 0;
};

// El directorio usa las mismas dos estructuras que la tabla de variables:
// - HashTable nombre -> posicion: buscar una funcion es O(1) promedio.
// - vector: conserva el orden de declaracion.
class DirectorioFunciones {
public:
    // Agrega la funcion. Regresa false (y no la agrega) si el nombre ya existe.
    bool agregar(const FuncInfo& funcion);

    // Regresa la funcion, o nullptr si no existe
    const FuncInfo* buscar(const std::string& nombre) const;

    // Acceso para llenar la funcion (sus parametros y variables). Debe existir.
    FuncInfo& obtener(const std::string& nombre);

    // Imprime el directorio y la tabla de variables de cada entrada (modo --tablas)
    void imprimir() const;

    // Todas las funciones en orden de declaracion; la primera es el programa.
    // La usa objeto.cpp para armar el archivo objeto.
    const std::vector<FuncInfo>& lista() const { return funciones; }

private:
    HashTable<std::string, size_t> indice;   // nombre -> posicion en el vector
    std::vector<FuncInfo> funciones;         // las funciones, en orden de declaracion
};

#endif
