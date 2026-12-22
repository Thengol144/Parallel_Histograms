************************************************************************************************
******************************** COMANDOS DE EJECUCIÓN *****************************************
************************************************************************************************

docker run --rm -it --user ubuntu -v $(pwd):/project mfisherman/onetbb

docker run --rm -it --memory 2Gb --cpus 2 --user ubuntu -v $(pwd):/project mfisherman/onetbb
docker run --rm -it --memory 4Gb --cpus 4 --user ubuntu -v $(pwd):/project mfisherman/onetbb
docker run --rm -it --memory 7Gb --cpus 7 --user ubuntu -v $(pwd):/project mfisherman/onetbb

g++ -g -std=c++17 sequential_histogram.cpp -pthread -ltbb
./a.out


Output en la frontera de sobreesfuerzo para la versión secuencial:


ubuntu@0629d8e654bd:/project$ g++ -g -std=c++17 sequential_histogram.cpp -pthread -ltbb
ubuntu@0629d8e654bd:/project$ ./a.out
Bins: 0 25 50 75 

Histogram: 24994658 50000064 75002244 100000000 

With size: 100000000
Total time: 3.55112 seconds
ubuntu@0629d8e654bd:/project$ g++ -g -std=c++17 sequential_histogram.cpp -pthread -ltbb
ubuntu@0629d8e654bd:/project$ ./a.out
Bins: 0 25 50 75 

Histogram: 249984207 499989022 749992784 1000000000 

With size: 1000000000
Total time: 35.6926 seconds
