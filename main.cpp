/*
Implement a simplified, in-memory version control system inspired by Git.
Manage versioned files with support for branching and historical inspection.
*//*
Manage a collection of files, each with its own version history represented as a tree.
Utilize the following data structures:
• Tree: To maintain the version history of each file. A node in the tree represents a specific version.
• HashMap: To provide fast, 𝑂(1) average-time lookups of versions by their unique ID.
• Heaps: To efficiently track system-wide file metrics, such as the most recently or frequently edited
files.
*//*
*//*
// Key Semantics

• Immutability: Only snapshotted versions are immutable. Non-snapshotted versions can be edited in
place.
• Versioning: Version IDs are unique per file and assigned sequentially, starting from 0.

Handle the cases of incorrect / inconsistent input as you deem appropriate (method must be mentioned in the README).
*/
#include <iostream>
#include <ctime>
#include <string>
#include <vector>
#include <sstream>
#include <unordered_map>

#define FILE_CHECK if (!folder.contains(fname)){std::cout << "FileError: File '" << fname << "' not found\n"; return;}
#define MODIFIED file->lastmod = time(NULL)
#define FNAME if (fname == "") {std::cout << "NameError: File name cannot be empty\n"; continue;}

/* Version (a TreeNode) structure
int version_id ;
string content ;
string message ; // Empty if not a snapshot
time_t created_timestamp ;
time_t snapshot_timestamp ; // Null if not a snapshot
TreeNode * parent;
vector < TreeNode *> children ;
*/


struct Version{
    int version_id;
    std::string content;
    std::string message;        
    time_t created_timestamp;
    time_t snapshot_timestamp; 
    Version* parent;
    std::vector<Version*> children;

    bool isSnapshot() {return snapshot_timestamp!=0;}

    Version(int id = 0, const std::string& content = ""){
        version_id = id;
        this->content = content;
        message = "";
        created_timestamp = time(NULL);
        snapshot_timestamp = 0;
        parent = nullptr;
    }
};

/* File object structure
TreeNode * root; // Implementation of the tree
TreeNode * active_version ;
map <int , TreeNode *> version_map ; // Implementation of the hashmap
int total_versions ;
*/
struct File{
    std::string name;
    Version* root;
    Version* active;
    std::unordered_map<int, Version*> version_map;
    int total_versions; 
    time_t lastmod; // updated whenever active content or snapshot changes

    File(const std::string& fname = ""){
        name = fname; 
        root = nullptr; 
        active = nullptr;
        total_versions = 0; 
        // lastmod = time(NULL);
    }
};

int findFile(const std::vector<File*>& vec, File* f) {
    int n = static_cast<int>(vec.size());
    for (int i=0; i<n; i++) { // Range-based for loop
        if (vec[i] == f) {
            return i;
        }
    }
    return -1;
}

struct recentHeap {
    std::vector<File*> files;

    void heapify(int i) {
        while (i>0) {
            int parent = (i-1)/2;
            if (files[parent]->lastmod >= files[i]->lastmod) break;
            std::swap(files[parent], files[i]);
            i = parent;
        }
    }

    void trickle(int i) {
        int n = static_cast<int>(files.size());
        while (true) {
            int l = 2*i + 1, r = 2*i + 2, best = i;
            if (l < n && files[l]->lastmod > files[best]->lastmod) best = l;
            if (r < n && files[r]->lastmod > files[best]->lastmod) best = r;
            if (best == i) break;
            std::swap(files[i], files[best]);
            i = best;
        }
    }

    void heapmod(File* f) {
        int I = findFile(files, f);
        if (I < 0) {
            files.push_back(f);
            int i = static_cast<int>(files.size()) - 1;
            heapify(i);
        }
        else {
            heapify(I);
            trickle(I);
        }
    }

};
struct biggestHeap {
    std::vector<File*> files;

    bool compareVersions(File* f1, File* f2) {
        if (f1->total_versions != f2->total_versions)
            return f1->total_versions > f2->total_versions;
        return f1->lastmod > f2->lastmod;
    }

    void heapify(int i) {
        while (i>0) {
            int parent = (i-1)/2;
            if (compareVersions(files[parent], files[i])) break;
            std::swap(files[parent], files[i]);
            i = parent;
        }
    }

    void trickle(int idx) {
        int n = static_cast<int>(files.size());
        while (true) {
            int l = 2*idx + 1, r = 2*idx + 2, best = idx;
            if (l < n && !compareVersions(files[best], files[l])) best = l;
            if (r < n && !compareVersions(files[best], files[r])) best = r;
            if (best == idx) break;
            std::swap(files[idx], files[best]);
            idx = best;
        }
    }

    void heapmod(File* f) {
        int I = findFile(files, f);
        if (I < 0) {
            files.push_back(f);
            int i = static_cast<int>(files.size()) - 1;
            heapify(i);
        }
        else {
            heapify(I);
            trickle(I);
        }
    }
};

std::unordered_map<std::string, File*> folder;
recentHeap heapRecent;
biggestHeap heapBiggest;

void updateHeaps(File* f) {
    heapRecent.heapmod(f);
    heapBiggest.heapmod(f);
}
// std::vector<File*> files;

// template <typename arrtype>
// void heapInsert(std::vector<File*>& files, File* file) {
//     int n = static_cast<int>(files.size());
//     if (n==0) {
//         files.push_back(file);
//         return;
//     }
//
// }

// CREATE <filename> Creates a file with a root version (ID 0), empty content,
// and an initial snapshot message.
void create(const std::string& fname, const std::string& content = ""){
    if (folder.contains(fname)){
        std::cout << "DuplicateError: '" << fname << "' already created at time " << ctime(&folder[fname]->root->created_timestamp) << '\n';
        return; 
    }
    File* file = new File(fname);
    Version* root = new Version(0, content);
    root->message = "Initial snapshot";
    root->created_timestamp = time(NULL);
    file->lastmod = root->snapshot_timestamp = root->created_timestamp;
    file->root = file->active = root;
    file->version_map[0] = root;
    file->total_versions = 1;
    folder[fname] = file;
    updateHeaps(file);
    std::cout << "Created '" << fname << "'\n";
}

// READ <filename> Displays the content of the file’s currently active version.
void read(const std::string& fname){
    FILE_CHECK
    File* file = folder[fname];
    // std::cout << "Reading from '" << fname << "' active version " << file->active->version_id << "\n";
    std::cout << file->active->content << "\n";
}

void newVersion(File* file, std::string content){
    int id = file->total_versions;
    Version* v = new Version(id, content);
    v->parent = file->active;
    file->active->children.push_back(v);
    file->version_map[id] = v;
    file->active = v;
    file->total_versions += 1;
    file->lastmod = v->created_timestamp;
}

// INSERT <filename> <content> Appends content to the file. This creates a new version if the active version
// is already a snapshot; otherwise, it modifies the active version in place.
void insert(const std::string& fname, const std::string& addtext) {
    FILE_CHECK
    File *file = folder[fname];
    bool snap{file->active->isSnapshot()};
    if (snap) {
        newVersion(file, addtext);
        // heapBiggest.heapmod(file);
    }
    else{
        file->active->content += addtext;
        file->lastmod = time(NULL);
        // heapRecent.heapmod(file);
    }
    updateHeaps(file);
    std::cout << "Added to '" << fname << (snap ? "' new" : "' active") << " version " << file->active->version_id << "\n";
}

// UPDATE <filename> <content> Replaces the file’s content. Follows the same versioning logic as INSERT.
void update(const std::string& fname, const std::string& newtext){
    FILE_CHECK
    File* file = folder[fname];
    if (file->active->isSnapshot()){
        newVersion(file, newtext);
        std::cout << "Created new version " << file->active->version_id << "\n";
        // heapBiggest.heapmod(file);
    } 
    else{
        file->active->content = newtext;
        file->active->created_timestamp = time(NULL);
        file->lastmod = file->active->created_timestamp;
        std::cout << "Replaced active version " << file->active->version_id << " content\n";
        // heapRecent.heapmod(file);
    }
    updateHeaps(file);
}

// SNAPSHOT <filename> <message> Marks the active version as a snapshot, making its content immutable.
// It stores the provided message and the current time.
void snapshot(const std::string& fname, const std::string& message = ""){
    FILE_CHECK
    File* file = folder[fname];
    bool snap{file->active->isSnapshot()};
    if (snap) {
        std::cout << "SnapshotError: '" << fname << "' active version already a snapshot\n";
        return;
    }
    file->active->message = message;
    file->active->snapshot_timestamp = time(NULL);
    // file->lastmod = file->active->snapshot_timestamp;
    std::cout << (snap ? "Updated" : "Marked") << " '" << fname << "' active version " << file->active->version_id << (snap ? "" : " as") << " snapshot\n";
}

// ROLLBACK <filename> [versionID] Sets the active version pointer to the specified version ID.
// If no ID is provided, it rolls back to the parent of the current active version.
void rollback(const std::string& fname, const int& id = -1) {
    FILE_CHECK
    File* file = folder[fname];
    int initID{file->active->version_id};
    if (id >= 0){
        if (!file->version_map.contains(id)) {
            std::cout << "IDError: Version " << id << " does not exist for '" << fname << "'\n";
            return;
        }
        if (!file->active->isSnapshot()) {
            file->active->message = "";
            file->active->snapshot_timestamp = time(NULL);
            // file->lastmod = file->active->snapshot_timestamp;
        }
        file->active = file->version_map[id];
        std::cout << "Rolled back '" << fname << "' initial active version " << initID << " to version " << id << "\n";
    }
    else{
        if (file->active->parent == nullptr){
            std::cout << "ParentError: Active version has no parent\n";
            return;
        }
        if (!file->active->isSnapshot()) {
            file->active->message = "";
            file->active->snapshot_timestamp = time(NULL);
            // file->lastmod = file->active->snapshot_timestamp;
        }
        file->active = file->active->parent;
        std::cout << "Rolled back '" << fname << "' initial active version " << initID << " to parent version " << file->active->version_id << "\n";
    }
}

// HISTORY <filename> Lists all snapshotted versions of the file chronologically, showing their ID,
// timestamp, and message.
void history(std::string fname){
    FILE_CHECK
    std::cout << "ID | Snapshot timestamp | Message\n";
    File* file = folder[fname];
    for (int i = 0; i < file->total_versions; i++) {
        Version* v = file->version_map[i];
        if (v->isSnapshot()) {
            std::cout << i << " | " << ctime(&v->snapshot_timestamp) << " | " << v->message << '\n';
        }
    }
}

// RECENT FILES Lists files in descending order of their last modification time.
void recentFiles(int num = 5) {
    std::cout << "--- Most Recently Modified Files ---\n";
    if (heapRecent.files.empty()) {
        std::cout << "(No files to show)\n";
        return;
    }
    
    // Create a temporary copy to avoid modifying the original heap
    recentHeap tempHeap = heapRecent;
    int count = 0;
    int heapSize = static_cast<int>(tempHeap.files.size());

    while(heapSize > 0 && count < num){
        File* topFile = tempHeap.files[0];
        
        // Print the top file's details
        std::cout << " - " << topFile->name << " (Modified: " << ctime(&topFile->lastmod) << ")";

        // "Pop" the heap: swap top with last, reduce size, and trickle down
        std::swap(tempHeap.files[0], tempHeap.files[heapSize - 1]);
        heapSize--;
        tempHeap.trickle(0);
        count++;
    }
    std::cout << "------------------------------------\n";
}

// BIGGEST TREES Lists files in descending order of their total version count.
void biggestTrees(int num = 5) {
    std::cout << "--- Files with Most Versions ---\n";
    if (heapBiggest.files.empty()) {
        std::cout << "(No files to show)\n";
        return;
    }

    // Create a temporary copy to avoid modifying the original heap
    biggestHeap tempHeap = heapBiggest;
    int count = 0;
    int heapSize = static_cast<int>(tempHeap.files.size());
    
    while(heapSize > 0 && count < num){
        File* topFile = tempHeap.files[0];
        
        // Print the top file's details
        std::cout << " - " << topFile->name 
                  << " (Versions: " << topFile->total_versions
                  << ", Modified: " << ctime(&topFile->lastmod) << ")";

        // "Pop" the heap: swap top with last, reduce size, and trickle down
        std::swap(tempHeap.files[0], tempHeap.files[heapSize - 1]);
        heapSize--;
        tempHeap.trickle(0);
        count++;
    }
    std::cout << "--------------------------------\n";
}

int main(){
    while (true) {
        std::string input;

        while (std::getline(std::cin, input)) {
            if (input.empty()) {
                std::cout << "EmptyError: Input empty\n";
                continue;
            }

            std::stringstream ss(input);
            std::string command;
            std::string fname;

            ss >> command >> fname;

            if (command == "CREATE" || command == "create") {
                std::string content;
                std::getline(ss >> std::ws, content);
                FNAME;
                create(fname, content);
            }
            else if (command == "READ" || command == "read") {
                FNAME;
                read(fname);
            }
            else if (command == "INSERT" || command == "insert") {
                std::string addtext;
                std::getline(ss >> std::ws, addtext);
                FNAME;
                insert(fname, addtext);
            }
            else if (command == "UPDATE" || command == "update") {
                std::string newtext;
                std::getline(ss >> std::ws, newtext);
                FNAME;
                update(fname, newtext);
            }
            else if (command == "SNAPSHOT" || command == "snapshot") {
                std::string message;
                std::getline(ss >> std::ws, message);
                FNAME;
                snapshot(fname, message);
            }
            else if (command == "ROLLBACK" || command == "rollback") {
                int id = -1;
                ss >> id;
                FNAME;
                rollback(fname, id);
            }
            else if (command == "HISTORY" || command == "history") {
                FNAME;
                history(fname);
            }
            else if (command == "QUIT" || command == "EXIT" || command == "quit" || command == "exit") {
                std::cout << "Closed application\n";
                return 0;
            }
            else if (command == "RECENT" || command == "recent") {
                recentFiles();
            }
            else if (command == "BIGGEST" || command == "biggest") {
                biggestTrees();
            }
            else {
                std::cout << "CommandError: Unknown command '" << command << "'\n";
            }
        }
    }
    return 0;
}

