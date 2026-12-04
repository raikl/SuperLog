#ifndef AGROSUPER_IMPORTPYTHON_H
#define AGROSUPER_IMPORTPYTHON_H
#include <map>
#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <sstream>
#include <codecvt>
#include <locale>


using namespace std;


string readFile(const string& filename)
{
	ifstream file(filename, ios::in | ios::binary);
	ostringstream ss;
	ss << file.rdbuf();
	return ss.str();
}

vector<string> split(const string& str, const string& delim, bool filaCompleta)
{
	vector<string> tokens;
	size_t prev = 0, pos = 0;
	do
	{
		pos = str.find(delim, prev);
		if (pos == string::npos) pos = str.length();
		string token = str.substr(prev, pos - prev);
		if (filaCompleta || !token.empty()) tokens.push_back(token);
		prev = pos + delim.length();
	} while (pos < str.length() && prev < str.length());
	return tokens;
}

class ImportPython {
private:
	map<string, vector<vector<string>>> mapData;
    vector<string> lineas_;

public:
	ImportPython(string nombreArchivo) {
		//ifstream archivo;
		//string linea;
		vector<vector<string>> dataStock, dataDemanda, dataMateriales, dataFamilias, dataCajasPallet, dataCostoProduccion, dataPreciosVenta, dataCV, dataTransportes, dataNodos, dataTViajes, dataCajasPalletDest;
		
		mapData.insert(make_pair("dataStock", dataStock));
		mapData.insert(make_pair("dataDemanda", dataDemanda));
		mapData.insert(make_pair("dataMateriales", dataMateriales));
		mapData.insert(make_pair("dataFamilias", dataFamilias));
		mapData.insert(make_pair("dataCajasPallet", dataCajasPallet));
		mapData.insert(make_pair("dataCostoProduccion", dataCostoProduccion));
		mapData.insert(make_pair("dataPreciosVenta", dataPreciosVenta));
		mapData.insert(make_pair("dataCV", dataCV));
		mapData.insert(make_pair("dataTransportes", dataTransportes));
		mapData.insert(make_pair("dataNodos", dataNodos));
		mapData.insert(make_pair("dataTViajes", dataTViajes));
		mapData.insert(make_pair("dataCajasPalletDest", dataCajasPalletDest));
		

		string converted_str = readFile(nombreArchivo);

		lineas_ = split(converted_str, "\n", true);

		//archivo.open(nombreArchivo);
		//while (std::getline(archivo, linea)) {
		for(string& linea: lineas_) {
			// READFIX V5.3a: archivos generados en Windows pueden venir con CRLF.
			// split(...,"\n") deja el '\r' al final de cada linea; en dataStock
			// eso puede transformarse en una llave espuria "\r" y luego producir
			// un vector vacio al consultar mapNodos[llave].
			if (!linea.empty() && linea.back() == '\r') {
				linea.pop_back();
			}
			if (linea.empty()) continue;

			vector<string> partes = split(linea, ":", true);
			if (partes.size() < 2) {
				cerr << "[READFIX] Linea mal formada, sin ':': [" << linea << "]" << endl;
				continue;
			}

			vector<string> columnas = split(partes[1], ";", true);
			mapData[partes[0]].push_back(columnas);
		}
		//archivo.close();
	}

	vector<vector<string>> obtenerMatriz(const string& llave) const {
        const auto it=mapData.find(llave);
        return it==mapData.end()?vector<vector<string>>():it->second;
    }
    const vector<string>& lineas() const {return lineas_;}
};
#endif // AGROSUPER_IMPORTPYTHON_H
