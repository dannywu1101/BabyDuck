// ============================================================
// BabyDuck - Tabla de Variables
// Una tabla por ambito: la global (del programa) y una por funcion.
//
// Cada funcion del Directorio de Funciones tiene su propia tabla
// (campo "variables" de FuncInfo, en directorio_funciones.hpp).
// Quien la llena y la consulta es semantica.cpp:
//   - declararVariables y agregarParametro llaman a agregar()
//   - usarVariable llama a buscar()
// ============================================================
#ifndef TABLA_VARIABLES_HPP
#define TABLA_VARIABLES_HPP

#include <string>
#include <vector>
#include "HashTable.h"   // tabla hash de la actividad previa (include/HashTable.h)
#include "tipos.hpp"     // enum Tipo

// Donde se declaro la variable
enum class Categoria { GLOBAL, PARAMETRO, LOCAL };

// Texto de la categoria ("variable global", "parametro", "variable local")
const char* nombreCategoria(Categoria categoria);

// Lo que se guarda de cada variable (un renglon de la tabla)
struct VarInfo {
    std::string nombre;
    Tipo tipo;             // int o float
    Categoria categoria;   // global, parametro o local
    int linea;             // linea donde se declaro (para los mensajes de error)
    int direccion;         // direccion virtual (Etapa 4, la reparte memoria.cpp)
};

// La tabla usa dos estructuras a la vez:
// - HashTable nombre -> posicion: buscar una variable es O(1) promedio.
// - vector: conserva el orden de declaracion (asi se imprime la tabla).
class TablaVariables {
public:
    // Agrega la variable. Regresa false (y no la agrega) si el nombre ya existe.
    bool agregar(const VarInfo& variable);

    // Regresa la variable, o nullptr si no existe en esta tabla
    const VarInfo* buscar(const std::string& nombre) const;

    // Cuantas variables tiene la tabla
    size_t tamano() const { return variables.size(); }

    // Imprime la tabla en orden de declaracion (modo --tablas)
    void imprimir() const;

private:
    HashTable<std::string, size_t> indice;   // nombre -> posicion en el vector
    std::vector<VarInfo> variables;          // las variables, en orden de declaracion
};

#endif
