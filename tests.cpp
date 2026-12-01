#define VECTORFORGE_TEST
#include "vector.cpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <type_traits>

using namespace std;


// Tiny test helpers (a failed check is reported, the remaining tests still run)

static int checks_run = 0;
static int checks_failed = 0;

#define CHECK(...)                                                          \
    do {                                                                    \
        ++checks_run;                                                       \
        if (!(__VA_ARGS__)) {                                               \
            ++checks_failed;                                                \
            cout << "  FAIL (line " << __LINE__ << "): " << #__VA_ARGS__    \
                 << "\n";                                                   \
        }                                                                   \
    } while (0)

bool approximately_equal(double a, double b, double tolerance = 0.0001) {
    return fabs(a - b) < tolerance;
}

template <typename ExceptionType, typename Function>
bool throws(Function function) {
    try {
        function();
    }
    catch (const ExceptionType&) {
        return true;
    }
    catch (...) {
        return false;
    }
    return false;
}

// true if the ids of "results" are exactly "expected", in the same order
bool ids_are(const vector<pair<double, int>>& results,
             const vector<int>& expected) {
    if (results.size() != expected.size()) return false;
    for (size_t i = 0; i < expected.size(); i++) {
        if (results[i].second != expected[i]) return false;
    }
    return true;
}

// true if distances are sorted from closest to farthest
bool sorted_by_distance(const vector<pair<double, int>>& results) {
    for (size_t i = 1; i < results.size(); i++) {
        if (results[i - 1].first > results[i].first) return false;
    }
    return true;
}

bool contains_id(const vector<pair<double, int>>& results, int id) {
    for (const auto& r : results) {
        if (r.second == id) return true;
    }
    return false;
}

// reads the sequence numbers (first column) of every line in a log file
vector<int> read_sequences(const string& path) {
    vector<int> sequences;
    ifstream in(path);
    string line;
    while (getline(in, line)) {
        istringstream ss(line);
        int seq;
        if (ss >> seq) sequences.push_back(seq);
    }
    return sequences;
}

// 1. Distance formulas against hand-calculated values

void test_metrics() {
    cout << "[metrics]\n";
    l2metric l2;
    cosineMetric cosine;
    dotMetric dot;

    vector<float> a = {1, 2, 3};
    vector<float> b = {4, 5, 6};

    // L2: sqrt(9 + 9 + 9) = sqrt(27)
    CHECK(approximately_equal(l2.calculate_distance(a, b), sqrt(27.0)));
    // identical vectors -> 0
    CHECK(approximately_equal(l2.calculate_distance(a, a), 0.0));
    // 3-4-5 triangle
    CHECK(approximately_equal(l2.calculate_distance({0, 0}, {3, 4}), 5.0));

    // Dot: 1*4 + 2*5 + 3*6 = 32, returned negated so smaller = closer
    CHECK(approximately_equal(dot.calculate_distance(a, b), -32.0));
    CHECK(approximately_equal(dot.calculate_distance({1, 0}, {0, 1}), 0.0));
    // larger dot product must give a smaller distance
    CHECK(dot.calculate_distance({1, 1}, {5, 5}) <
          dot.calculate_distance({1, 1}, {2, 2}));

    // Cosine: same direction -> 0
    CHECK(approximately_equal(cosine.calculate_distance(a, {2, 4, 6}), 0.0));
    // orthogonal -> 1
    CHECK(approximately_equal(cosine.calculate_distance({1, 0, 0}, {0, 1, 0}), 1.0));
    // opposite direction -> 2
    CHECK(approximately_equal(cosine.calculate_distance({1, 2, 3}, {-1, -2, -3}), 2.0));
    // 1 - 32 / (sqrt(14) * sqrt(77)) = 0.025368
    CHECK(approximately_equal(cosine.calculate_distance(a, b), 0.025368, 0.00001));

    // invalid inputs
    CHECK(throws<invalid_argument>([&]() { l2.calculate_distance({1, 2}, {1, 2, 3}); }));
    CHECK(throws<invalid_argument>([&]() { l2.calculate_distance({}, {}); }));
    CHECK(throws<invalid_argument>([&]() { dot.calculate_distance({1, 2}, {1, 2, 3}); }));
    CHECK(throws<invalid_argument>([&]() { dot.calculate_distance({}, {}); }));
    CHECK(throws<invalid_argument>([&]() { cosine.calculate_distance({1, 2}, {1, 2, 3}); }));
    CHECK(throws<invalid_argument>([&]() { cosine.calculate_distance({0, 0, 0}, {1, 2, 3}); }));
    CHECK(throws<invalid_argument>([&]() { cosine.calculate_distance({1, 2, 3}, {0, 0, 0}); }));
}

void test_metric_factory() {
    cout << "[metric factory]\n";

    auto l2 = create_metric("l2");
    auto cosine = create_metric("cosine");
    auto dot = create_metric("dot");

    CHECK(dynamic_cast<l2metric*>(l2.get()) != nullptr);
    CHECK(dynamic_cast<cosineMetric*>(cosine.get()) != nullptr);
    CHECK(dynamic_cast<dotMetric*>(dot.get()) != nullptr);

    CHECK(throws<invalid_argument>([&]() { create_metric("manhattan"); }));
    CHECK(throws<invalid_argument>([&]() { create_metric(""); }));
}


// 2. Vector store


void test_storage() {
    cout << "[storage]\n";

    CHECK(throws<invalid_argument>([&]() { VectorStore bad(0); }));
    CHECK(throws<invalid_argument>([&]() { VectorStore bad(-3); }));

    VectorStore store(3);
    CHECK(store.get_dimension() == 3);

    vector<float> result;

    store.insert(1, {1, 2, 3});
    CHECK(store.getVector(1, result));
    CHECK((result == vector<float>{1, 2, 3}));

    // inserting an existing ID updates it
    store.insert(1, {4, 5, 6});
    CHECK(store.getVector(1, result));
    CHECK((result == vector<float>{4, 5, 6}));
    CHECK(store.get_all_vectors().size() == 1);

    // explicit update
    store.update_vector(1, {7, 8, 9});
    CHECK(store.getVector(1, result));
    CHECK((result == vector<float>{7, 8, 9}));

    // wrong dimension / empty insert is rejected
    store.insert(2, {1, 2});
    CHECK(!store.getVector(2, result));
    store.insert(3, {});
    CHECK(!store.getVector(3, result));

    // wrong-dimension update keeps the old vector
    store.update_vector(1, {10, 20});
    CHECK(store.getVector(1, result));
    CHECK((result == vector<float>{7, 8, 9}));

    // updating a missing id does not create it
    store.update_vector(50, {1, 1, 1});
    CHECK(!store.getVector(50, result));

    // delete
    store.delete_vector(1);
    CHECK(!store.getVector(1, result));
    CHECK(store.get_all_vectors().empty());

    // deleting a missing id is harmless
    store.delete_vector(1);
    CHECK(store.get_all_vectors().empty());
}

// 3. Top-K search (20+ vectors, several metrics)


void test_search_l2_many_vectors() {
    cout << "[search: l2, 25 vectors]\n";

    VectorStore store(3);
    l2metric metric;
    bruteForceSearch searcher;

    // ids 100..124, vector i lies at x = i + 1
    for (int i = 0; i < 25; i++) {
        store.insert(100 + i, {static_cast<float>(i + 1), 0, 0});
    }

    // query at the origin: closest is the smallest x
    auto top3 = searcher.top_k(store, metric, {0, 0, 0}, 3);
    CHECK(ids_are(top3, {100, 101, 102}));
    CHECK(approximately_equal(top3[0].first, 1.0));
    CHECK(approximately_equal(top3[2].first, 3.0));

    auto top5 = searcher.top_k(store, metric, {0, 0, 0}, 5);
    CHECK(ids_are(top5, {100, 101, 102, 103, 104}));

    // query in the middle (x = 10.2): order must be 10, 11, 9, 12, 8
    auto mid3 = searcher.top_k(store, metric, {10.2f, 0, 0}, 3);
    CHECK(ids_are(mid3, {109, 110, 108}));

    auto mid5 = searcher.top_k(store, metric, {10.2f, 0, 0}, 5);
    CHECK(ids_are(mid5, {109, 110, 108, 111, 107}));
    CHECK(sorted_by_distance(mid5));

    // full result list is sorted closest -> farthest
    auto all = searcher.top_k(store, metric, {10.2f, 0, 0}, 25);
    CHECK(all.size() == 25);
    CHECK(sorted_by_distance(all));
}

void test_search_dot_and_cosine() {
    cout << "[search: dot and cosine]\n";

    bruteForceSearch searcher;

    // dot: bigger dot product = closer
    {
        VectorStore store(3);
        dotMetric metric;
        for (int i = 0; i < 25; i++) {
            store.insert(100 + i, {static_cast<float>(i + 1), 0, 0});
        }
        auto top3 = searcher.top_k(store, metric, {1, 0, 0}, 3);
        CHECK(ids_are(top3, {124, 123, 122}));
        auto top5 = searcher.top_k(store, metric, {1, 0, 0}, 5);
        CHECK(ids_are(top5, {124, 123, 122, 121, 120}));
    }

    // cosine: only the direction matters, not the length
    {
        VectorStore store(2);
        cosineMetric metric;
        store.insert(1, {100, 0});    // same direction as the query, very long
        store.insert(2, {1, 1});
        store.insert(3, {0, 1});
        store.insert(4, {-1, 0});
        auto results = searcher.top_k(store, metric, {1, 0.1f}, 4);
        CHECK(ids_are(results, {1, 2, 3, 4}));
        CHECK(sorted_by_distance(results));
    }
}

void test_search_skips_zero_vectors_for_cosine() {
    cout << "[search: zero vector with cosine]\n";

    VectorStore store(3);
    cosineMetric metric;
    bruteForceSearch searcher;

    store.insert(1, {1, 0, 0});
    store.insert(2, {0, 0, 0});   // cosine cannot compare this one
    store.insert(3, {0, 1, 0});

    vector<pair<double, int>> visited;
    auto results = searcher.top_k(store, metric, {1, 0, 0}, 5, &visited);

    // search must not crash, the zero vector is just skipped
    CHECK(ids_are(results, {1, 3}));
    CHECK(!contains_id(results, 2));
    CHECK(visited.size() == 2);

    // a zero query vector matches nothing
    auto none = searcher.top_k(store, metric, {0, 0, 0}, 5);
    CHECK(none.empty());
}


// 4. Update and delete through the engine

void test_update_and_delete() {
    cout << "[engine: update and delete]\n";

    const string path = "test_update_delete.log";
    remove(path.c_str());

    l2metric metric;
    bruteForceSearch searcher;
    vectorEngine engine(3, metric, searcher, path);

    engine.insert(1, {1, 0, 0});
    engine.insert(2, {5, 0, 0});
    engine.insert(3, {9, 0, 0});

    auto before = engine.search(3, {0, 0, 0});
    CHECK(ids_are(before, {1, 2, 3}));

    // re-inserting id 1 with new values must use the new values
    engine.insert(1, {20, 0, 0});
    auto after_update = engine.search(3, {0, 0, 0});
    CHECK(ids_are(after_update, {2, 3, 1}));
    CHECK(approximately_equal(after_update[2].first, 20.0));

    // the new value is found exactly when we query for it
    auto exact = engine.search(1, {20, 0, 0});
    CHECK(ids_are(exact, {1}));
    CHECK(approximately_equal(exact[0].first, 0.0));

    // deleted ids disappear from results
    CHECK(engine.remove(2));
    auto after_delete = engine.search(10, {0, 0, 0});
    CHECK(ids_are(after_delete, {3, 1}));
    CHECK(!contains_id(after_delete, 2));

    // a deleted id can be inserted again
    engine.insert(2, {0.5f, 0, 0});
    auto reinserted = engine.search(1, {0, 0, 0});
    CHECK(ids_are(reinserted, {2}));

    remove(path.c_str());
}


// 5. Edge cases

void test_edge_cases() {
    cout << "[edge cases]\n";

    const string path = "test_edge_cases.log";
    remove(path.c_str());

    l2metric metric;
    bruteForceSearch searcher;
    vectorEngine engine(3, metric, searcher, path);

    // searching an empty engine
    CHECK(engine.search(3, {0, 0, 0}).empty());

    engine.insert(1, {1, 0, 0});
    engine.insert(2, {2, 0, 0});
    engine.insert(3, {3, 0, 0});

    // k = 0 and negative k
    CHECK(engine.search(0, {0, 0, 0}).empty());
    CHECK(engine.search(-1, {0, 0, 0}).empty());

    // k larger than the number of vectors returns everything
    auto all = engine.search(100, {0, 0, 0});
    CHECK(ids_are(all, {1, 2, 3}));

    // mismatched dimensions
    CHECK(throws<invalid_argument>([&]() { engine.search(2, {1, 2}); }));
    CHECK(throws<invalid_argument>([&]() { engine.insert(9, {1, 2}); }));
    CHECK(throws<invalid_argument>([&]() { engine.insert(9, {1, 2, 3, 4}); }));
    CHECK(throws<invalid_argument>([&]() { engine.insert(9, {}); }));

    // rejected inserts must not have been stored
    CHECK(ids_are(engine.search(10, {0, 0, 0}), {1, 2, 3}));

    // deleting an id that does not exist
    CHECK(!engine.remove(999));
    CHECK(ids_are(engine.search(10, {0, 0, 0}), {1, 2, 3}));

    // a log file that cannot be opened is reported
    CHECK(throws<runtime_error>([&]() {
        vectorEngine bad(3, metric, searcher, "no_such_folder/test.log");
    }));

    remove(path.c_str());
}


// 6. Logging and crash recovery

void test_recovery() {
    cout << "[recovery]\n";

    const string path = "test_recovery.log";
    remove(path.c_str());

    l2metric metric;
    bruteForceSearch searcher;

    vector<pair<double, int>> original;

    // insert 5, delete 2, then "crash" (engine goes out of scope)
    {
        vectorEngine engine(3, metric, searcher, path);

        engine.insert(1, {1, 0, 0});
        engine.insert(2, {2, 0, 0});
        engine.insert(3, {3, 0, 0});
        engine.insert(4, {4, 0, 0});
        engine.insert(5, {5, 0, 0});
        CHECK(engine.remove(2));
        CHECK(engine.remove(4));

        original = engine.search(10, {0, 0, 0});
        CHECK(ids_are(original, {1, 3, 5}));
    }

    // the log has one line per operation with increasing sequence numbers
    {
        vector<int> sequences = read_sequences(path);
        CHECK(sequences.size() == 7);
        bool increasing = true;
        for (size_t i = 0; i < sequences.size(); i++) {
            if (sequences[i] != static_cast<int>(i) + 1) increasing = false;
        }
        CHECK(increasing);
    }

    // new engine on the same log file: results must be identical
    {
        vectorEngine recovered(3, metric, searcher, path);

        auto results = recovered.search(10, {0, 0, 0});
        CHECK(results.size() == original.size());
        for (size_t i = 0; i < original.size() && i < results.size(); i++) {
            CHECK(results[i].second == original[i].second);
            CHECK(approximately_equal(results[i].first, original[i].first));
        }

        // running recovery explicitly again changes nothing
        recovered.recover();
        auto again = recovered.search(10, {0, 0, 0});
        CHECK(ids_are(again, {1, 3, 5}));

        // deleted vectors stay deleted
        CHECK(!contains_id(again, 2));
        CHECK(!contains_id(again, 4));

        // operations after recovery are logged too
        recovered.insert(6, {6, 0, 0});
    }

    // third engine sees the insert made after the first recovery
    {
        vectorEngine second_recovery(3, metric, searcher, path);
        auto results = second_recovery.search(10, {0, 0, 0});
        CHECK(ids_are(results, {1, 3, 5, 6}));
    }

    // sequence numbers keep increasing across restarts (no restart from 1)
    {
        vector<int> sequences = read_sequences(path);
        CHECK(sequences.size() == 8);
        bool increasing = true;
        for (size_t i = 1; i < sequences.size(); i++) {
            if (sequences[i] <= sequences[i - 1]) increasing = false;
        }
        CHECK(increasing);
    }

    // an update that was logged is recovered with the new value
    {
        vectorEngine engine(3, metric, searcher, path);
        engine.insert(1, {50, 0, 0});
    }
    {
        vectorEngine engine(3, metric, searcher, path);
        auto results = engine.search(1, {50, 0, 0});
        CHECK(ids_are(results, {1}));
        CHECK(approximately_equal(results[0].first, 0.0));
    }

    // two different log files do not affect each other
    {
        const string other = "test_recovery_other.log";
        remove(other.c_str());
        vectorEngine fresh(3, metric, searcher, other);
        CHECK(fresh.search(10, {0, 0, 0}).empty());
        remove(other.c_str());
    }

    remove(path.c_str());
}

void test_log_is_not_copyable() {
    cout << "[log RAII]\n";

    // the log owns an open file, so copying must be impossible
    CHECK(!is_copy_constructible<vectorLog>::value);
    CHECK(!is_copy_assignable<vectorLog>::value);

    // a log file is created on construction
    const string path = "test_log_raii.log";
    remove(path.c_str());
    {
        vectorLog log(path, 3);
        log.log_insert(1, {1, 2, 3});
        log.log_delete(1);
        CHECK(throws<invalid_argument>([&]() { log.log_insert(2, {1, 2}); }));
    }
    CHECK(read_sequences(path).size() == 2);
    remove(path.c_str());
}


// 7. Bonus: search tracking


void test_bonus_tracking() {
    cout << "[bonus: visited tracking]\n";

    const string path = "test_bonus.log";
    remove(path.c_str());

    l2metric metric;
    bruteForceSearch searcher;
    vectorEngine engine(3, metric, searcher, path);

    engine.insert(1, {1, 0, 0});
    engine.insert(2, {2, 0, 0});
    engine.insert(3, {3, 0, 0});

    vector<pair<double, int>> visited;
    auto results = engine.search(2, {0, 0, 0}, &visited);

    // only the top 2 are returned, but all 3 vectors were scanned
    CHECK(ids_are(results, {1, 2}));
    CHECK(visited.size() == 3);
    CHECK(contains_id(visited, 1));
    CHECK(contains_id(visited, 2));
    CHECK(contains_id(visited, 3));

    // recorded distances are the real distances
    for (const auto& v : visited) {
        CHECK(approximately_equal(v.first, static_cast<double>(v.second)));
    }

    // visited is cleared at the start of every search
    engine.search(1, {0, 0, 0}, &visited);
    CHECK(visited.size() == 3);

    // searching without tracking still works
    CHECK(ids_are(engine.search(1, {0, 0, 0}), {1}));

    // empty engine: nothing visited
    {
        const string empty_path = "test_bonus_empty.log";
        remove(empty_path.c_str());
        vectorEngine empty_engine(3, metric, searcher, empty_path);
        vector<pair<double, int>> none;
        empty_engine.search(3, {0, 0, 0}, &none);
        CHECK(none.empty());
        remove(empty_path.c_str());
    }

    remove(path.c_str());
}

// ---------------------------------------------------------------------------

int main() {
    test_metrics();
    test_metric_factory();
    test_storage();
    test_search_l2_many_vectors();
    test_search_dot_and_cosine();
    test_search_skips_zero_vectors_for_cosine();
    test_update_and_delete();
    test_edge_cases();
    test_recovery();
    test_log_is_not_copyable();
    test_bonus_tracking();

    cout << "\n" << (checks_run - checks_failed) << " / " << checks_run
         << " checks passed\n";

    if (checks_failed == 0) {
        cout << "ALL TESTS PASSED SUCCESSFULLY!\n";
        return 0;
    }
    cout << checks_failed << " CHECK(S) FAILED\n";
    return 1;
}
