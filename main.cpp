#include <openssl/sha.h>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <vector>
#include <string>
#include <fstream>



using namespace std;
namespace fs = filesystem;

string sha(fs::path fpath) {
    ifstream file(fpath, ios::binary);
    if (!file) {
        cerr << "File could not be opened: " << fpath << endl;
        return "";
    }

    SHA_CTX sha_ctx;
    SHA1_Init(&sha_ctx);

    char buffer[8192];
    while (file.read(buffer, sizeof(buffer))) {
        SHA1_Update(&sha_ctx, buffer, file.gcount());
    }

    if (file.gcount() > 0) {
        SHA1_Update(&sha_ctx, buffer, file.gcount());
    }

    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1_Final(hash, &sha_ctx);

    return string(reinterpret_cast<const char*>(hash), SHA_DIGEST_LENGTH);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        cerr << "The path is not specified." << endl;
        return 1;
    }

    fs::path p(argv[1]);
    if (!fs::is_directory(p)) {
        cerr << "No such directory" << endl;
        return 1;
    }

    unordered_map<string, vector<fs::path>> data;
    error_code errc;
    auto rdi = fs::recursive_directory_iterator(p,fs::directory_options::skip_permission_denied,errc);
    for (auto end = fs::recursive_directory_iterator(); rdi != end; rdi.increment(errc)) {
        if (errc) {
            cerr << "Directory walk error"<< endl;
            errc.clear();
            continue;
        }
        auto entry = *rdi;
        if (!entry.is_regular_file()) continue;
        string hash = sha(entry.path());
        if (hash.empty()) {
            cerr << "Empty hash: " << entry << endl;
            continue;
        }

        data[hash].push_back(entry.path());
    }

    for (const auto& spis : data) {
        if (spis.second.size() <= 1) continue;
        const auto& vec = spis.second;
        fs::path orig = vec[0];
        for (auto it = vec.begin() + 1;it != vec.end();it++) {
            error_code err;
            fs::path hl = *it;
            hl += ".hardlink.tmp";
            while (fs::exists(hl)) hl += '_';
            fs::create_hard_link(orig, hl, err);

            if (err) {
                cerr << "Error when creating a hard link: " << (*it)
                    << " -> " << orig << " as " << hl
                    << ": " << err.message() << " (code " << err.value() << ")" << endl;
                continue;
            }

            fs::remove(*it, err);
            if (err) {
                cerr << "error when deleting file: " << (*it) << endl;
                fs::remove(hl);
                continue;
            }

            fs::rename(hl, (*it), err);
            if (err) {
                cerr << "error when deleting file: " << (*it) << endl;
                fs::remove(hl);
                continue;
            }
        }
    }
}