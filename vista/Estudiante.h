#pragma once
#define _HAS_STD_BYTE 0
#include "Persona.h"
#include "ConexionBD.h"
#include <iostream>
#include <mysql.h>
#include <string>
#include <regex> 

using namespace std;    

class Estudiante : public Persona {
private:
    string codigo;
    int id_estudiante = 0;

    // --- VALIDACIÓN DETALLADA ---
    bool validarEntradas() {
        bool esValido = true;

        // 1. Validar Código (E + 3 números)
        if (!regex_match(codigo, regex("^E\\d{3}$"))) {
            cout << "\n[ALERTA]: El CODIGO '" << codigo << "' es invalido." << endl;
            cout << "          -> Formato correcto: E seguido de 3 numeros (ej. E001)." << endl;
            esValido = false;
        }

        // 2. Validar Nombres (Solo letras y espacios)
        regex filtroLetras("^[a-zA-ZáéíóúÁÉÍÓÚñÑ\\s]+$");
        if (nombres.empty() || !regex_match(nombres, filtroLetras)) {
            cout << "\n[ALERTA]: El campo NOMBRES es invalido." << endl;
            cout << "          -> No debe estar vacio y solo puede contener letras." << endl;
            esValido = false;
        }

        // 3. Validar Apellidos (Solo letras y espacios)
        if (apellidos.empty() || !regex_match(apellidos, filtroLetras)) {
            cout << "\n[ALERTA]: El campo APELLIDOS es invalido." << endl;
            cout << "          -> No debe estar vacio y solo puede contener letras." << endl;
            esValido = false;
        }

        // 4. Validar Teléfono (8 dígitos)
        string telStr = to_string(telefono);
        if (telStr.length() != 8) {
            cout << "\n[ALERTA]: El TELEFONO es invalido." << endl;
            cout << "          -> Debe tener exactamente 8 digitos (tienes " << telStr.length() << ")." << endl;
            esValido = false;
        }

        // 5. Validar Fecha (Opcional pero recomendado: YYYY-MM-DD)
        if (!regex_match(fecha_nacimiento, regex("^\\d{4}-\\d{2}-\\d{2}$"))) {
            cout << "\n[ALERTA]: La FECHA DE NACIMIENTO es invalida." << endl;
            cout << "          -> Formato requerido: YYYY-MM-DD (ej. 2005-10-25)." << endl;
            esValido = false;
        }

        if (!esValido) {
            cout << "\n--- EL REGISTRO NO SE PROCESO POR ERRORES EN LOS DATOS ---\n" << endl;
        }

        return esValido;
    }

public:
    Estudiante() {}
    Estudiante(string nom, string ape, string dir, int tel, string fn, int id_ts, string cod, int id_e)
        : Persona(nom, ape, dir, tel, fn, id_ts) {
        codigo = cod;
        id_estudiante = id_e;
    }

    void setId_estudiante(int e) { id_estudiante = e; }
    void setCodigo(string c) { codigo = c; }
    void setNombres(string n) { nombres = n; }
    void setApellidos(string a) { apellidos = a; }
    void setDireccion(string d) { direccion = d; }
    void setTelefono(int t) { telefono = t; }
    void setFecha_nacimiento(string f) { fecha_nacimiento = f; }
    void setId_tipo_sangre(int ts) { id_tipo_sangre = ts; }

    void crear() {
        if (!validarEntradas()) return; 

        ConexionBD cn = ConexionBD();
        cn.abrir_conexion();
        if (cn.getConector()) {

            string check = "SELECT "
                "(SELECT COUNT(*) FROM estudiantes WHERE codigo = '" + codigo + "'), "
                "(SELECT COUNT(*) FROM tipos_sangre WHERE id_tipo_sangre = " + to_string(id_tipo_sangre) + ")";

            if (mysql_query(cn.getConector(), check.c_str()) == 0) {
                MYSQL_RES* res = mysql_store_result(cn.getConector());
                MYSQL_ROW row = mysql_fetch_row(res);
                if (row) {
                    if (atoi(row[0]) > 0) {
                        cout << "\n[ERROR BD]: El codigo '" << codigo << "' ya esta registrado en el sistema." << endl;
                        mysql_free_result(res);
                        cn.cerrar_conexion();
                        return;
                    }
                    if (atoi(row[1]) == 0) {
                        cout << "\n[ERROR BD]: El ID de tipo de sangre (" << id_tipo_sangre << ") no existe." << endl;
                        mysql_free_result(res);
                        cn.cerrar_conexion();
                        return;
                    }
                }
                mysql_free_result(res);
            }

            string consulta = "INSERT INTO estudiantes(codigo,nombres,apellidos,direccion,telefono,fecha_nacimiento,id_tipo_sangre) VALUES ('" + codigo + "','" + nombres + "','" + apellidos + "','" + direccion + "'," + to_string(telefono) + ",'" + fecha_nacimiento + "'," + to_string(id_tipo_sangre) + ")";

            if (mysql_query(cn.getConector(), consulta.c_str()) == 0) {
                cout << "\n[EXITO]: Estudiante registrado correctamente." << endl;
            }
            else {
                cout << "\n[ERROR]: Fallo al insertar: " << mysql_error(cn.getConector()) << endl;
            }
        }
        cn.cerrar_conexion();
    }

    void leer() {
        ConexionBD cn = ConexionBD();
        MYSQL_ROW fila;
        MYSQL_RES* resultado;
        cn.abrir_conexion();
        if (cn.getConector()) {
            string consulta = "SELECT e.id_estudiante, e.codigo, e.nombres, e.apellidos, e.direccion, e.telefono, e.fecha_nacimiento, ts.sangre FROM estudiantes e INNER JOIN tipos_sangre ts ON e.id_tipo_sangre = ts.id_tipo_sangre";

            if (mysql_query(cn.getConector(), consulta.c_str()) == 0) {
                resultado = mysql_store_result(cn.getConector());
                cout << "\n--- LISTADO DE ESTUDIANTES ---" << endl;
                while (fila = mysql_fetch_row(resultado)) {
                    cout << fila[0] << " | " << fila[1] << " | " << fila[2] << " " << fila[3] << " | " << fila[4] << " | " << fila[5] << " | " << fila[6] << " | " << fila[7] << endl;
                }
                mysql_free_result(resultado);
            }
        }
        cn.cerrar_conexion();
    }

    void actualizar() {
        if (!validarEntradas()) return;

        ConexionBD cn = ConexionBD();
        cn.abrir_conexion();
        if (cn.getConector()) {
            string consulta = "UPDATE estudiantes SET codigo='" + codigo + "', nombres='" + nombres + "', apellidos='" + apellidos + "', direccion='" + direccion + "', telefono=" + to_string(telefono) + ", fecha_nacimiento='" + fecha_nacimiento + "', id_tipo_sangre=" + to_string(id_tipo_sangre) + " WHERE id_estudiante=" + to_string(id_estudiante);

            if (mysql_query(cn.getConector(), consulta.c_str()) == 0) {
                cout << "\n[EXITO]: Registro actualizado." << endl;
            }
            else {
                cout << "\n[ERROR]: " << mysql_error(cn.getConector()) << endl;
            }
        }
        cn.cerrar_conexion();
    }

    void borrar() {
        if (id_estudiante <= 0) {
            cout << "\n[ALERTA]: Debe seleccionar un ID de estudiante valido para eliminar." << endl;
            return;
        }
        ConexionBD cn = ConexionBD();
        cn.abrir_conexion();
        if (cn.getConector()) {
            string consulta = "DELETE FROM estudiantes WHERE id_estudiante = " + to_string(id_estudiante);
            if (mysql_query(cn.getConector(), consulta.c_str()) == 0) {
                cout << "\n[EXITO]: Registro eliminado." << endl;
            }
            else {
                cout << "\n[ERROR]: " << mysql_error(cn.getConector()) << endl;
            }
        }
        cn.cerrar_conexion();
    }
};