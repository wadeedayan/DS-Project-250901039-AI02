// test_all.cpp
// Runs ALL test files in one program and prints a summary table.
// (Every test file can also be compiled and run alone, see the first lines of each file.)
// Run:  g++ -O2 -std=c++11 -Wall -Wextra -Isrc tests/test_all.cpp -o test_all.exe
//       .\test_all.exe
#define TEST_ALL

#include "test_song_loader.cpp"
#include "test_grow_array.cpp"
#include "test_random_util.cpp"
#include "test_dynamic_array.cpp"
#include "test_doubly_linked_list.cpp"
#include "test_hash_table.cpp"
#include "test_bst.cpp"
#include "test_hash_bst_playlist.cpp"
#include "test_std_reference.cpp"
#include "test_playlist_contract.cpp"
#include "test_memory_timer.cpp"
#include "test_dataset.cpp"
#include "test_integration.cpp"

int main() {
    struct Entry { const char* name; int failed; };
    Entry results[13];
    int n = 0;
    results[n].name = "Song and CSV loader";            results[n++].failed = runSongLoaderTests();
    results[n].name = "GrowArray";                      results[n++].failed = runGrowArrayTests();
    results[n].name = "Random helper and shuffle";      results[n++].failed = runRandomUtilTests();
    results[n].name = "DynamicArray";                   results[n++].failed = runDynamicArrayTests();
    results[n].name = "DoublyLinkedList";               results[n++].failed = runDoublyLinkedListTests();
    results[n].name = "HashTable";                      results[n++].failed = runHashTableTests();
    results[n].name = "TitleBST";                       results[n++].failed = runBstTests();
    results[n].name = "HashBSTPlaylist";                results[n++].failed = runHashBstPlaylistTests();
    results[n].name = "StdReferencePlaylist";           results[n++].failed = runStdReferenceTests();
    results[n].name = "Playlist contract (all four)";   results[n++].failed = runPlaylistContractTests();
    results[n].name = "Memory tracker, timer, leaks";   results[n++].failed = runMemoryTimerTests();
    results[n].name = "Dataset";                        results[n++].failed = runDatasetTests();
    results[n].name = "Integration";                    results[n++].failed = runIntegrationTests();

    std::cout << "\n==================== SUMMARY ====================\n";
    int suitesFailed = 0;
    for (int i = 0; i < n; i++) {
        std::cout << "  " << (results[i].failed == 0 ? "PASS" : "FAIL") << "  " << results[i].name << "\n";
        if (results[i].failed != 0) suitesFailed++;
    }
    std::cout << "-------------------------------------------------\n"
              << "  Total: " << testutil::passedRef() << " checks passed, " << testutil::failedRef() << " failed\n"
              << (suitesFailed == 0 ? "  ALL TESTS PASSED\n" : "  SOME TESTS FAILED\n");
    return suitesFailed == 0 ? 0 : 1;
}
