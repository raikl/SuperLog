# -*- coding: utf-8 -*-
import sys
import subprocess
import contenedor



def ejecutar(tieneSolucion):
    if tieneSolucion:
        #################################
        ## Sección C++
        #################################
        compartido = contenedor.Contenedor().datosEstandarizados
        cmd = [
            "DFS.exe", 
            compartido.pathTmp + "/testout-v13largo.csv",
            compartido.pathTmp + "/testout-V13cuad.csv",
            compartido.pathTmp,
            str(int(compartido.conCuadratura)),
            compartido.pathTmp + "/exportCPP.txt"
            ]
        try:
            isWindows = False
            try:
                isWindows = hasattr(sys, 'getwindowsversion')
            except:
                pass

            if not isWindows:
                #Linux/Mac
                cmd[0] = "./" + cmd[0]

            proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

            # Imprime cada línea a medida que el binario la genera
            while True:
                salida = proc.stdout.readline()
                if not salida and proc.poll() is not None:
                    break
                if salida:
                    print(salida.strip())                         

            # if isWindows:
            #     #Windows
            #     proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

            #     # Imprime cada línea a medida que el binario la genera
            #     while True:
            #         salida = proc.stdout.readline()
            #         if not salida and proc.poll() is not None:
            #             break
            #         if salida:
            #             print(salida.strip())                         

            # else:
            #     #Linux/Mac
            #     cmd[0] = "./" + cmd[0]
            #     proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            #     proc.wait()
            #     (stdout, stderr) = proc.communicate()

            #     for line in str(stdout)[2:-1].replace("\\r", "").split("\\n"):
            #        print(line)

            #     if proc.returncode != 0:
            #        raise ValueError("[C++] Error de ejecición. " + stderr);

        except subprocess.CalledProcessError as e:
            contenedor.Contenedor().colorActualLog = contenedor.bcolors.FAIL
            print("#########################- STDOUT -#####################################")
            print('{}'.format(e.output.decode(sys.getfilesystemencoding())))
            print("#########################- STDERR -#####################################")
            print('{}'.format(e.stderr.decode(sys.getfilesystemencoding())))
            contenedor.Contenedor().colorActualLog = contenedor.bcolors.PURPLE
            raise ValueError("[C++] Error de ejecición. " + e.stderr.decode(sys.getfilesystemencoding()));
    else:
        raise ValueError("El modelo no tiene solución.");
