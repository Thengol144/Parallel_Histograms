#include <iostream>
#include <vector>
#include <algorithm>
#include <tbb/tbb.h>
#include <random>

#include "oneapi/tbb/blocked_range.h"
#include "oneapi/tbb/parallel_for.h"
#include "oneapi/tbb/parallel_reduce.h"
#include "oneapi/tbb/parallel_scan.h"

#define NUM_BUCKETS 4
#define MAX_VALUE 100
#define SIZE 10000000
#define DISTRIBUTION Distribution::UNIFORME
#define PUNTO_EQUILIBRIO 4000

enum class Distribution {
    UNIFORME,
    SESGADA
};

using namespace std;
using namespace oneapi;

void generate_random_vector(std::vector<float>& vector, Distribution distribution = Distribution::UNIFORME) {

    float bin_size = (float) MAX_VALUE / (float) NUM_BUCKETS;

    std::vector<float> pesos(NUM_BUCKETS, 0.1f / std::max(1, NUM_BUCKETS - 1));
    pesos[0] = 0.9f;
    const unsigned seed = std::random_device{}();

    oneapi::tbb::parallel_for(
        oneapi::tbb::blocked_range<int>(0,vector.size()),
        [&](tbb::blocked_range<int> r){

            std::mt19937 gen(seed + r.begin());
            std::uniform_int_distribution<int> uniform_dis(0, MAX_VALUE);
            std::discrete_distribution<int> biased_dis(pesos.begin(), pesos.end());
            std::uniform_int_distribution<int> offset(0, bin_size-1);


            for (int i=r.begin(); i<r.end(); i++){

                if (distribution == Distribution::UNIFORME) {
                    vector[i] = uniform_dis(gen);
                } else if (distribution == Distribution::SESGADA) {
                    vector[i] = biased_dis(gen) * bin_size + offset(gen);
                }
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

    auto in = std::vector<float>(SIZE);
    auto bins = std::vector<float>(NUM_BUCKETS);
    auto bins_count = std::vector<int>(NUM_BUCKETS, 0);
    auto histogram = std::vector<int>(NUM_BUCKETS, 0);

    oneapi::tbb::parallel_invoke(
        [&]{generate_random_vector(in, DISTRIBUTION);},
        [&]{set_bins(bins);}
    );

    tbb::tick_count t0 = tbb::tick_count::now();

    if (SIZE < PUNTO_EQUILIBRIO) {
        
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

    } else {
        
        count_input(bins, in, bins_count);
        generate_histogram(bins_count, histogram);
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
    if (SIZE < PUNTO_EQUILIBRIO) {
        cout << "USING SEQUENTIAL VERSION" << endl;
    } else {
        cout << "USING PARALLEL VERSION" << endl;
    }
    cout << "Total time: " << (tbb::tick_count::now() - t0).seconds() << " seconds" << endl;

    return 0;
}