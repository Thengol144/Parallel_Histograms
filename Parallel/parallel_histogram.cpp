#include <iostream>
#include <vector>
#include <algorithm>
#include <tbb/tbb.h>

#include "oneapi/tbb/blocked_range.h"
#include "oneapi/tbb/parallel_for.h"
#include "oneapi/tbb/parallel_reduce.h"
#include "oneapi/tbb/parallel_scan.h"

#define NUM_BUCKETS 4
#define MAX_VALUE 100

using namespace std;
using namespace oneapi;

void generate_random_vector(std::vector<float>& vector) {
    oneapi::tbb::parallel_for(
        oneapi::tbb::blocked_range<int>(0,vector.size()),
        [&](tbb::blocked_range<int> r){
            for (int i=r.begin(); i<r.end(); i++){
                vector[i] = rand() % MAX_VALUE;
            }
        }
    );
}

void set_bins(std::vector<float>& bins) {

    float bin_size = (float) MAX_VALUE / (float) NUM_BUCKETS;

    oneapi::tbb::parallel_for(
        oneapi::tbb::blocked_range<int>(0,bins.size()),
        [&](tbb::blocked_range<int> r){
            for (int i=r.begin(); i<r.end(); i++){
                bins[i] = i * bin_size;
            }
        }
    );
}

void count_input(std::vector<float>& bins, std::vector<float>& in, std::vector<int>& bins_count) {

    std::vector<int> initial_vector(bins_count.size(), 0);

    bins_count = oneapi::tbb::parallel_reduce(
        oneapi::tbb::blocked_range<int>(0, in.size()), initial_vector,
        [&](tbb::blocked_range<int> r, std::vector<int> local_bins_count) {
            for (int i = r.begin(); i < r.end(); i++) {
                for (int j = 0; j < local_bins_count.size(); j++) {
                    if (in[i] >= bins[j] && (j == local_bins_count.size() - 1 || in[i] < bins[j + 1])) {
                        local_bins_count[j]++;
                        break;
                    }
                }
            }
            return local_bins_count;
        },
        [](std::vector<int> a, std::vector<int> b) {
            for (int i = 0; i < a.size(); i++) {
                a[i] += b[i];
            }
            return a;
        }
    );
}

void generate_histogram(std::vector<int>& bins_count, std::vector<int>& histogram) {

    oneapi::tbb::parallel_scan(
        oneapi::tbb::blocked_range<int>(0, bins_count.size()), 0,
        [&](tbb::blocked_range<int> r, int sum, bool is_final_scan) {
            for (int i = r.begin(); i < r.end(); i++) {
                sum += bins_count[i];
                if (is_final_scan) {
                    histogram[i] = sum;
                }
            }
            return sum;
        },
        [](int a, int b) {
            return a + b; 
        }
    );
}


int main ()
{
    // Con 9 ceros ya sufre la versión secuencial
    int size = 1000000000;

    auto in = std::vector<float>(size);
    auto bins = std::vector<float>(NUM_BUCKETS);
    auto bins_count = std::vector<int>(NUM_BUCKETS, 0);
    auto histogram = std::vector<int>(NUM_BUCKETS, 0);

    oneapi::tbb::parallel_invoke(
        [&]{generate_random_vector(in);},
        [&]{set_bins(bins);}
    );


    tbb::tick_count t0 = tbb::tick_count::now();

    count_input(bins, in, bins_count);

    generate_histogram(bins_count, histogram);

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
    cout << "With size: " << size << endl;
    cout << "Total time: " << (tbb::tick_count::now() - t0).seconds() << " seconds" << endl;

    return 0;
}