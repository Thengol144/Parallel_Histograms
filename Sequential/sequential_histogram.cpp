#include <iostream>
#include <vector>
#include <algorithm>
#include <tbb/tbb.h>

#define NUM_BINS 4
#define MAX_VALUE 100
#define SIZE 10000000

using namespace std;

int main ()
{

    static vector<int>  in(SIZE);
    static vector<int>  bins(NUM_BINS);
    static vector<int>  bins_count(NUM_BINS, 0);
    static vector<int>  histogram(NUM_BINS, 0);

    generate(in.begin(), in.end(), []() { return rand() % MAX_VALUE; });

    float bin_size = (float) MAX_VALUE / (float) NUM_BINS;

    for (int i = 0; i < bins.size(); i++) {
        bins[i] = i * bin_size;
    }

    tbb::tick_count t0 = tbb::tick_count::now();

    for (int i = 0; i < in.size(); i++) {
        for (int j = 0; j < bins.size(); j++) {
            if (in[i] >= bins[j] && (j == bins.size() - 1 || in[i] < bins[j + 1])) {
                bins_count[j]++;
                break;
            }
        }
    }

    for (int i = 0; i < bins_count.size(); i++) {
        for (int j = i; j >= 0; j--) {
            histogram[i] += bins_count[j];
        }
    }

    /*
    cout << "Input: ";
    for (int i = 0; i < in.size(); i++) {
        cout << in[i] << " ";
    }
    cout << endl << endl;
    */
    cout << "Bins: [ ";
    for (int i = 0; i < bins.size(); i++) {
        cout << bins[i] << " ";
    }
    cout << "]" << endl << endl;
    cout << "Histogram: [ ";
    for (int i = 0; i < histogram.size(); i++) {
        cout << histogram[i] << " ";
    }
    cout << "]" << endl << endl;
    cout << "With size: " << SIZE << endl;
    cout << "Total time: " << (tbb::tick_count::now() - t0).seconds() << " seconds" << endl;

    return 0;
}