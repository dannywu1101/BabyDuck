#!/bin/bash
# ============================================================
# Test-plan de BabyDuck (todas las etapas)
#   tests/tokens/     -> salida de --tokens igual a *.esperado
#   tests/validos/    -> el programa debe aceptarse (codigo 0)
#   tests/sintaxis/   -> debe fallar con "Error sintactico"
#   tests/lexico/     -> debe fallar con "Error lexico"
#   tests/semantica/  -> codigo 1 y mensajes iguales a *.esperado
#   tests/tablas/     -> salida de --tablas igual a *.esperado
#   tests/cubo/       -> salida de --cubo igual a cubo.esperado
#   tests/cuadruplos/ -> salida de --cuadruplos igual a *.esperado
#   tests/ejecucion/  -> salida de --ejecutar igual a *.esperado
#                        (si existe *.entrada, es lo que lee el programa con read)
#   tests/objeto/     -> el archivo .obj que genera --compilar igual a *.esperado
#   ejemplos/         -> programas completos (primos, mcd, potencia...): su salida
#                        con *.entrada debe ser igual a *.esperado
#   Uso del programa  -> argumentos invalidos dan codigo 2
#
# Cada caso es un archivo .bd (un programa BabyDuck). Los .esperado
# guardan la salida correcta, y la prueba pasa si la salida es identica.
# ============================================================
cd "$(dirname "$0")"     # las rutas son relativas a la carpeta tests/
BIN=../babyduck
pass=0                   # cuantas pruebas pasaron
fail=0                   # cuantas fallaron

# Imprimen el resultado de una prueba y lo cuentan
ok()   { echo "  [OK]    $1"; pass=$((pass + 1)); }
bad()  { echo "  [FALLA] $1  ($2)"; fail=$((fail + 1)); }

# Compara la salida de "babyduck <opcion> archivo" contra archivo.esperado
expect_output() {
    local dir=$1 option=$2
    for f in "$dir"/*.bd; do
        name=$(basename "$f" .bd)
        if diff <($BIN $option "$f" 2>&1) "$dir/$name.esperado" > /dev/null; then
            ok "$name"
        else
            bad "$name" "salida distinta a lo esperado"
        fi
    done
}

echo "== Scanner: tokens =="
expect_output tokens --tokens

echo "== Programas validos =="
for f in validos/*.bd; do
    name=$(basename "$f" .bd)
    out=$($BIN "$f" 2>&1)
    if [ $? -eq 0 ]; then ok "$name"; else bad "$name" "$out"; fi
done

# Casos que deben fallar: revisa codigo 1 y el tipo de error
expect_error() {
    local dir=$1 kind=$2 forbidden=$3
    for f in "$dir"/*.bd; do
        name=$(basename "$f" .bd)
        out=$($BIN "$f" 2>&1)
        code=$?
        if [ $code -ne 1 ] || ! echo "$out" | grep -q "$kind"; then
            bad "$name" "se esperaba '$kind', salio codigo $code"
        elif [ -n "$forbidden" ] && echo "$out" | grep -q "$forbidden"; then
            bad "$name" "no debe tener '$forbidden'"
        else
            ok "$name -> $(echo "$out" | grep "$kind" | head -1)"
        fi
    done
}

echo "== Errores de sintaxis =="
expect_error sintaxis "Error sintactico" "Error lexico"

echo "== Errores lexicos =="
expect_error lexico "Error lexico"

# Errores semanticos: codigo 1 y los mensajes exactos (texto y linea).
# Los .esperado no tienen errores lexicos ni sintacticos.
echo "== Errores semanticos =="
for f in semantica/*.bd; do
    name=$(basename "$f" .bd)
    out=$($BIN "$f" 2>&1)
    code=$?
    if [ $code -ne 1 ]; then
        bad "$name" "se esperaba codigo 1, salio $code"
    elif [ "$out" != "$(cat "semantica/$name.esperado")" ]; then
        bad "$name" "mensajes distintos a lo esperado"
    else
        ok "$name -> $(echo "$out" | head -1)"
    fi
done

echo "== Directorio de Funciones y Tablas de Variables =="
expect_output tablas --tablas

echo "== Cubo semantico =="
if diff <($BIN --cubo 2>&1) cubo/cubo.esperado > /dev/null; then
    ok "cubo"
else
    bad "cubo" "salida distinta a lo esperado"
fi

# Cuadruplos: la fila completa debe ser identica a la esperada
echo "== Cuadruplos =="
expect_output cuadruplos --cuadruplos

# Ejecucion: lo que imprime el programa en la maquina virtual debe ser
# identico a lo esperado. Los casos x18 a x22 son errores de ejecucion.
# x25 y x26 son los ejemplos de la documentacion (factorial y Fibonacci).
echo "== Ejecucion en la maquina virtual =="
for f in ejecucion/*.bd; do
    name=$(basename "$f" .bd)
    input=/dev/null                                   # sin entrada, read falla
    [ -f "ejecucion/$name.entrada" ] && input="ejecucion/$name.entrada"
    if diff <($BIN --ejecutar "$f" < "$input" 2>&1) "ejecucion/$name.esperado" > /dev/null; then
        ok "$name"
    else
        bad "$name" "salida distinta a lo esperado"
    fi
done

# Ejemplos: programas completos de la carpeta ejemplos/. Cada uno tiene
# su entrada (lo que lee con read) y su salida esperada.
echo "== Ejemplos =="
for f in ../ejemplos/*.bd; do
    name=$(basename "$f" .bd)
    if diff <($BIN --ejecutar "$f" < "../ejemplos/$name.entrada" 2>&1) "../ejemplos/$name.esperado" > /dev/null; then
        ok "$name"
    else
        bad "$name" "salida distinta a lo esperado"
    fi
done

# Archivo objeto, parte 1: el .obj que genera --compilar debe ser
# identico al esperado (funciones, constantes y cuadruplos).
echo "== Archivo objeto: contenido =="
for f in objeto/*.bd; do
    name=$(basename "$f" .bd)
    obj="objeto/$name.obj"                # archivo que genera --compilar
    $BIN --compilar "$f" > /dev/null 2>&1
    if diff "$obj" "objeto/$name.esperado" > /dev/null 2>&1; then
        ok "$name"
    else
        bad "$name" "archivo objeto distinto a lo esperado"
    fi
    rm -f "$obj"                          # no se dejan archivos generados
done

# Archivo objeto, parte 2: compilar a .obj y ejecutar el .obj debe dar la
# misma salida que ejecutar el .bd directo. Se usan los mismos programas
# de tests/ejecucion. Un programa con errores no debe generar .obj.
echo "== Archivo objeto: compilar y luego ejecutar =="
for f in ejecucion/*.bd; do
    name=$(basename "$f" .bd)
    obj="ejecucion/$name.obj"
    input=/dev/null
    [ -f "ejecucion/$name.entrada" ] && input="ejecucion/$name.entrada"
    rm -f "$obj"
    if $BIN --compilar "$f" > /dev/null 2>&1; then
        if diff <($BIN --ejecutar "$obj" < "$input" 2>&1) "ejecucion/$name.esperado" > /dev/null; then
            ok "$name (desde el .obj)"
        else
            bad "$name" "el .obj no da la misma salida"
        fi
    elif [ -e "$obj" ]; then
        bad "$name" "un programa invalido no debe generar .obj"
    else
        ok "$name (invalido: no genera .obj)"
    fi
    rm -f "$obj"
done

# Uso incorrecto del programa: debe terminar con codigo 2
expect_usage() {
    local name=$1
    shift
    $BIN "$@" > /dev/null 2>&1
    local code=$?
    if [ $code -eq 2 ]; then ok "$name"; else bad "$name" "salio codigo $code"; fi
}

echo "== Uso del programa =="
expect_usage "u01_sin_argumentos"
expect_usage "u02_archivo_inexistente" tests/no_existe.bd
expect_usage "u03_tokens_sin_archivo" --tokens
expect_usage "u04_opcion_invalida" --otra validos/v01_minimo.bd
expect_usage "u05_demasiados_argumentos" --tokens validos/v01_minimo.bd extra
expect_usage "u06_tablas_sin_archivo" --tablas
expect_usage "u07_cubo_con_archivo" --cubo validos/v01_minimo.bd
expect_usage "u08_cuadruplos_sin_archivo" --cuadruplos
expect_usage "u09_ejecutar_sin_archivo" --ejecutar
expect_usage "u10_compilar_sin_archivo" --compilar
expect_usage "u11_objeto_inexistente" --ejecutar objeto/no_existe.obj
# Un archivo que no tiene el formato de un objeto
echo "esto no es un objeto" > objeto/tmp_invalido.obj
expect_usage "u12_objeto_sin_formato" --ejecutar objeto/tmp_invalido.obj
rm -f objeto/tmp_invalido.obj

# Un objeto con el formato correcto pero con un salto a un cuadruplo que
# no existe: la maquina virtual lo detecta y termina con codigo 3
echo "== Archivo objeto modificado a mano =="
printf 'BabyDuck objeto\nfunciones 1\np 2 0 0 0 0\nconstantes 0\ncuadruplos 2\ngoto _ _ 99\nend _ _ _\n' > objeto/tmp_salto.obj
$BIN --ejecutar objeto/tmp_salto.obj > /dev/null 2>&1
code=$?
if [ $code -eq 3 ]; then ok "m01_salto_fuera_de_la_fila"; else bad "m01_salto_fuera_de_la_fila" "salio codigo $code"; fi
rm -f objeto/tmp_salto.obj

echo
echo "Resultado: $pass pasaron, $fail fallaron"
[ $fail -eq 0 ]     # el script termina con error si alguna prueba fallo
