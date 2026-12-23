************************************************************************************************
******************************** COMANDOS DE EJECUCIÓN *****************************************
************************************************************************************************

Lanzamos el contenedor desde la carpeta correspondiente a la versión que se quiera ejecutar:

    docker run --rm -it --user ubuntu -v $(pwd):/project mfisherman/onetbb

Una vez dentro de la consola del contenedor ejecutamos la versión que queramos (ejemplo de la versión flexible):

    g++ -g -std=c++17 flexible_histogram.cpp -pthread -ltbb
    ./a.out


************************************************************************************************
************************************* EXPLICACIÓN **********************************************
************************************************************************************************

El repositorio resultante consta de dos implementaciones para la resulución del problema, la 
primera es una versión secuencial que se emplea como referencia para la segunda, que es una versión 
paralelizable, además tenemos una versión flexible que consiste en una fusión de ambas.

Se recomienda trabajar únicamente con la versión flexible, ya que permite modificar los elementos 
a analizar, tamaño del vector de entrada, distribución de los valores, cantidad de bins y además 
tiene implementada la decisión de emplear la versión secuencial o paralela como se explicará más adelante.

Se ha decidido medir únicamente el tiempo de procesamiento de los datos de entrada como si se obtuvieran 
ya inicializados y listos para tratar, de esta manera estamos comparando el tiempo de generación de la 
solución de ambas versiones.

La versión secuencial fue la primera en implementarse y simplemente genera el conteo de valores por bin y 
el histograma de manera secuencial mediante bucles for que recorren los vectores.

La versión paralela emplea parallel_invoke y parallel_for para la generación del vector de entrada y la 
configuración del vector de bins, esto no afecta al tiempo medido, pero se ha visto conveniente emplearlos. 
Para lo que respecta a la generación de la solución, para el conteo de valores para cada bin se emplea 
parallel_reduce, para dividir el vector de entrada en bloques más pequeños, hacer el conteo de manera local 
y finalmente unir los conteos para obtener el global, por otra parte el histograma se obtiene mediante un 
parallel_scan, ya que se adapta perfectamente a la tarea que se busca debido a que fue diseñado precisamente 
para poder paralelizar la acumulación de prefijos, precisamente este tipo de suma acumulada se ha visto como 
ejemplo en clase y como es el proceso de propagación empleando el "left value" y la condición is_final_scan 
para actualizar el valor final.

Cabe recalcar que se pueden modificar diferentes factores para realizar pruebas, los cuales son los siguientes:

    - Tamaño del vector de entrada (SIZE)
    - Granularidad de los bins (NUM_BINS)
    - Distribución de los valores (DISTRIBUTION), cuyos valores pueden ser UNIFORME o SESGADA


************************************************************************************************
*************************************** ANÁLISIS ***********************************************
****************************************** Y ***************************************************
************************************* CONCLUSIONES *********************************************
************************************************************************************************

DISTRIBUCIÓN: 

Respecto al uso de una distribución sesgada donde el 90% de los valores van a parar al mismo bin y el 10% 
restante a los demás, se ha apreciado una mejora palpable en los tiempos de ejecución de ambas versiones (secuencial 
y paralela) respecto  a los obtenidos con una distribución uniforme. 

Esto se debe a que en esta implementación la distribución sesgada concentra ese 90% en el primer bin, el cual es el 
primero en evaluar durante el conteo, por tanto en la mayoría de casos se encuentra el bin correcto en la primera 
evaluación y el resto de bins no se comprueban, es por ello que baja considerablemente el tiempo de ejcución. 

Por otro lado se intuye que dependiendo del bin que concentre dicho sesgo, esa mejora puede variar, incluso convertirse
en un empeoramiento del tiempo de ejecución si dicho bin resulta ser, por ejemplo, el último, lo cual obligaría en la 
mayoría de casos a comprobar todos los bins hasta el último. En lo que respecta a que el sesgo caiga en uno de los 
bins intermedios, el tiempo de ejecución se vería perjudicado de manera directamente proporcional a la cercanía al 
último bin, el cual es el peor caso para nuestra distribución sesgada.

CANTIDAD DE BINS:

Para ambas implementaciones (secuencial y paralela) el tiempo de ejecución crece de manera directamente proporcional 
a la granularidad de los bins (sin importar la distribución empleada), lo cual tiene todo el sentido debido a que 
cuantos más bins se deban comprobar, más tiempo se requerirá para realizar el conteo.

FLEXIBILIDAD:

Para realizar la versión flexible se han tomado muestras de los tiempos de ejecución de las diferentes versiones, 
secuencial y paralela, con diferentes tamaños del vector de entrada y diferentes granularidades, cuyos resultados se encuentran en el pdf adjunto en el repositorio.

NOTA: dado que la distribución afecta de manera equivalente a ambas versiones, las mediciones se han realizado 
    únicamente con la distribución uniforme.

Al representar los valores obtenidos mediante gráficas, se puede apreciar que la versión paralela comienza a ser más 
eficiente que la secuencial en un punto entre los tamaños 1000 y 10000 del vector de entrada (para todas las 
granularidades de bins analizadas), debido a que las pruebas realizadas no son lo suficientemente cuantiosas como 
para obtener un punto de corte exacto, se ha decidido darle un valor de corte estimado, teniendo como referencias 
las gráficas. Ese punto se intuye que se encuentra alrededor del valor 4000 y ha sido este valor el elegido como punto 
de inflexión sobre el que se tomará la decisión de emplear la versión secuencial o la paralela. 

En definitiva, cuando el tamaño del vector de entrada sea inferior a los 4000 valores se empleará la implementación 
secuencial y cuando sea igual o mayor se empleará la paralela.

CONCLUSIONES:

La implementación paralela presenta una sobrecarga atribuida al proceso de sincronización y comunicación de los 
diferentes hilos que emplea, es por ello que para tamaños pequeños presenta un desempeño inferior al de la implementación
secuencial. La paralelización comienza a valer la pena con tamaños grandes (a partir de 4000 valores aproximadamente), 
punto en el cual la sobrecarga queda amortizada por la reducción del tiempo de ejecución obtenida gracias a la paralelización.

Como conclusión final obtenemos que la paralelización es una herramienta realmente útil que nos puede reducir el tiempo de 
ejecución, siempre y cuando la mejora compense la sobrecarga que exige la paralelización.

NOTA: Se recomienda consultar el pdf adjunto al que se hace referencia en este informe.
