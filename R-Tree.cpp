#include <iostream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <chrono>
#include <math.h>
#include <sstream>
#include <unordered_set>
#include <array>

#include <functional>

using namespace std;

// 3D Bounding Box structure
template <typename T>
struct BoundingBox3D
{
    T minX, minY, minZ;
    T maxX, maxY, maxZ;

    // Default constructor (needed when returning an "empty" box)
    BoundingBox3D()
        : minX(0), minY(0), minZ(0), maxX(0), maxY(0), maxZ(0) {}

    // Constructor to initialise the bounding box with two opposite corners
    BoundingBox3D(T x1, T y1, T z1, T x2, T y2, T z2)
        : minX(std::min(x1, x2)), minY(std::min(y1, y2)), minZ(std::min(z1, z2)),
          maxX(std::max(x1, x2)), maxY(std::max(y1, y2)), maxZ(std::max(z1, z2)) {}

    // Check if this bounding box intersects with another
    bool intersects(const BoundingBox3D& other) const
    {
        return !(maxX < other.minX || minX > other.maxX ||
                 maxY < other.minY || minY > other.maxY ||
                 maxZ < other.minZ || minZ > other.maxZ);
    }

    // Expand this bounding box to include another
    void expand(const BoundingBox3D& other)
    {
        minX = std::min(minX, other.minX);
        minY = std::min(minY, other.minY);
        minZ = std::min(minZ, other.minZ);
        maxX = std::max(maxX, other.maxX);
        maxY = std::max(maxY, other.maxY);
        maxZ = std::max(maxZ, other.maxZ);
    }

    // Calculate the volume of this bounding box
    float volume() const
    {
        return (maxX - minX) * (maxY - minY) * (maxZ - minZ);
    }

    // Return the intersecting bounding box, or an empty one if no intersection
    BoundingBox3D getIntersection(const BoundingBox3D& other) const
    {
        if (!intersects(other)) return BoundingBox3D();

        return BoundingBox3D(
            std::max(minX, other.minX), std::max(minY, other.minY), std::max(minZ, other.minZ),
            std::min(maxX, other.maxX), std::min(maxY, other.maxY), std::min(maxZ, other.maxZ)
        );
    }

    // Print the bounding box coordinates
    void printBox() const
    {
        std::cout << "[" << minX << ", " << minY << ", " << minZ << "] - ["
                  << maxX << ", " << maxY << ", " << maxZ << "]";
    }
};

// Triangle structure
template <typename T>
struct Triangle
{
    // Triangle vertices
    T x1, y1, z1; // Vertex 1
    T x2, y2, z2; // Vertex 2
    T x3, y3, z3; // Vertex 3

    // Function to get the bounding box for this triangle, returns its vertices
    BoundingBox3D<T> getBoundingBox() const
    {
        return BoundingBox3D<T>(
            min({x1, x2, x3}), min({y1, y2, y3}), min({z1, z2, z3}),
            max({x1, x2, x3}), max({y1, y2, y3}), max({z1, z2, z3}));
    }
};

// R-Tree Node structure
template <typename T>
struct RTreeNode
{
    // Boolean to check whether this is a leaf node or an internal node
    // Leaf nodes contain data objects (triangles)
    // Internal nodes store pointers to their child nodes
    bool isLeaf;

    // "BoundingBox3D", the RTreeNode pointer, and "Triangle" are all stored as vectors

    // Each node has a list of 3D bounding boxes representing spatial regions covered by either child nodes or triangles
    vector<BoundingBox3D<T>> entries;

    // Points to the child nodes of the current node
    // Only used in internal nodes (leaf nodes have no children)
    vector<RTreeNode*> children;

    // Stores actual data (triangles)
    // Only applies to leaf nodes since internal nodes cannot store data
    vector<Triangle<T>> triangles;

    // Constructor to initialise whether the node is a leaf node or an internal node
    RTreeNode(bool leaf) : isLeaf(leaf){}

    // Destructor for memory clean-up to prevent memory leaks
    // Iterates over the children and deallocates memory for each dynamically created child node
    ~RTreeNode()
    {
        for (auto child : children)
        {
            delete child;
        }
    }

    // Function to add an entry to this node
    void addEntry(const BoundingBox3D<T>& box, const Triangle<T>& triangle, RTreeNode* child = nullptr)
    {
        // Adds the bounding box, "box", to the "entries" vector
        entries.push_back(box);

        // Checks if the node is a leaf node or an internal node

        // If isLeaf == true, the triangle is added to the "triangles" vector, meaning this node is storing data
        // The child parameter is ignored
        if (isLeaf)
        {
            // push_back means a new entry has been added to the end of "triangle"
            triangles.push_back(triangle);
        }
        // If isLeaf == false, the child node pointer is added to the "children" vector
        // The triangle parameter is ignored since internal nodes do not store data
        else
        {
            // push_back means a new entry has been added to the end of "child"
            children.push_back(child);
        }
    }

    // Boolean to check whether the node is full
    bool isFull() const
    {
        // Checks whether the number of entries currently stored in the node has reached or exceeded "maxEntries"
        return entries.size() >= maxEntries;
    }

    // Dynamically define the maximum number of entries that a node can hold before it needs to split
    static double maxEntries;

    // Dynamically define the minimum number of entries that a node can hold before it can split
    static double minEntries;

    // Function to print the node's content
    // "level" represents the depth of the current node in the tree (defaults to 0 for the root node)
    void print(int level = 0) const
    {
        // Indent to visually offset child nodes
        string indent(level * 2, ' ');

        // Prints whether the current node is leaf or internal
        cout << indent << (isLeaf ? "Leaf" : "Internal") << " Node:\n";

        // Loops through the "entries" vector, printing each bounding box by calling its "print()" function
        for (size_t i = 0; i < entries.size(); ++i)
        {
            cout << indent << "  ";
            entries[i].print();

            // If the current node is a leaf, it accesses the corresponding triangle in the "triangles" vector
            if (isLeaf)
            {
                cout << " Triangle: ("
                     << triangles[i].x1 << ", " << triangles[i].y1 << ", " << triangles[i].z1 << "), "
                     << "(" << triangles[i].x2 << ", " << triangles[i].y2 << ", " << triangles[i].z2 << "), "
                     << "(" << triangles[i].x3 << ", " << triangles[i].y3 << ", " << triangles[i].z3 << ")";
            }
            // If the node is an internal node, it recursively calls "print()" on its child nodes,
            // passing "level + 1" to increase the indentation for the next level.
            else
            {
                cout << " -> Child Node\n";
                children[i]->print(level + 1);
            }
            cout << "\n";
        }
    }
};

// Initialise maxEntries (provide a default value for when setMaxEntries() is not used)
template <typename T>
double RTreeNode<T>::maxEntries = 52;

// Initialise minEntries
template <typename T>
double RTreeNode<T>::minEntries = RTreeNode::maxEntries/2;

// R-Tree class
template <typename T>
class RTree
{
public:
    // Constructor to initialise the R-Tree with a root node that is a leaf
    RTree() : root(new RTreeNode<T>(true)){}

    // Destructor to delete the root node which recursively cleans up memory for the entire R-Tree
    ~RTree()
    {
        delete root;
    }

    // Get the R-Tree root
    RTreeNode<T>* getRoot() const
    {
        return root;
    }

    // Sets the maximum number of entries (node capacity) based on page size
    void setMaxEntries(int pageSize)
    {
        RTreeNode<T>::maxEntries = pageSize / sizeof(BoundingBox3D<T>);
    }

    // Function to insert a triangle into the R-Tree (insertion)
    void insert(const Triangle<T>& triangle)
    {
        // Calculate the bounding box for the triangle
        BoundingBox3D<T> box = triangle.getBoundingBox();

        // Insert the triangle and bounding box into the R-Tree
        RTreeNode<T>* splitNode = insertInternal(root, box, triangle);

        // If the root node splits, create a new root with the two split nodes as children
        if (splitNode)
        {
            // Create a new root as an internal node
            RTreeNode<T>* newRoot = new RTreeNode<T>(false);

            // Add the bounding box and pointers to the old root and the split node as entries in the new root
            newRoot->addEntry(getBoundingBox(root), Triangle<T>{}, root);
            newRoot->addEntry(getBoundingBox(splitNode), Triangle<T>{}, splitNode);

            // Update the root pointer
            root = newRoot;
        }
    }

    // Function to count the time taken to insert a triangle into the R-Tree
    void insertWithTiming(const Triangle<T>& triangle)
    {
        using namespace chrono;
        auto start = chrono::steady_clock::now();

        // Insert into the R-Tree
        insert(triangle);

        auto stop = chrono::steady_clock::now();
        auto duration = duration_cast<microseconds>(stop - start);
        cout << "Insertion Time: " << duration.count() / 1000.0 << " ms" << endl;
    }

    // Function to print out the entire R-Tree structure
    void print() const
    {
        cout << "R-Tree Structure:\n";

        // Recursively prints the tree starting from the root node
        root->print();
    }

    // Wrapper function for spatial join querying
    void spatialJoin(const RTree<T>& treeB, vector<pair<Triangle<T>, Triangle<T>>>& results) const
    {
        // Start recursive spatial join with root nodes of both trees
        spatialJoinInternal(this->root, treeB.root, results);
    }

    // Function to compute the bounding box of a node
    BoundingBox3D<T> getBoundingBox(RTreeNode<T>* node) const
    {
        // Start with the bounding box of the first entry
        BoundingBox3D<T> bbox = node->entries[0];

        // Expand the bounding box to include all entries in the node
        for (size_t i = 1; i < node->entries.size(); ++i)
        {
            bbox.expand(node->entries[i]);
        }

        // Return the final bounding box
        return bbox;
    }

    // Function to set the new root of the tree
    void setRoot(RTreeNode<T>* newRoot)
    {
        root = newRoot;
    }

    // Wrapper function to count the number of triangles stored in the R-Tree
    size_t countTriangles() const
    {
        return countTrianglesRecursive(root);
    }

private:
    // Pointer to the root node of the R-Tree
    RTreeNode<T>* root;

    // Recursive function to insert a triangle and bounding box into the R-Tree (insertion)
    RTreeNode<T>* insertInternal(RTreeNode<T>* node, const BoundingBox3D<T>& box, const Triangle<T>& triangle)
    {
        // If the node is a leaf, add the bounding box and triangle directly
        if (node->isLeaf)
        {
            node->addEntry(box, triangle);

            // If the node is full after insertion, split it and return the resulting split node (new node)
            if (node->isFull())
            {
                return quadraticSplitNode(node);
            }

            // No split needed, therefore return "nullptr"
            return nullptr;
        }

        // If the node is an internal node, find the best child node to insert into
        int bestIndex = 0;
        double minEnlargement = numeric_limits<double>::max();

        // Loop through all child bounding boxes and choose the one that requires the smallest enlargement
        for (size_t i = 0; i < node->entries.size(); ++i)
        {
            // Copy current bounding box
            BoundingBox3D<T> expandedBox = node->entries[i];

            // Expand the copy to include the new entry
            expandedBox.expand(box);
            T enlargement = expandedBox.volume() - node->entries[i].volume();

            if (enlargement < minEnlargement)
            {
                minEnlargement = enlargement;

                // Update the index of the best child node
                bestIndex = i;
            }
        }

        // Recursively insert into the chosen child node
        RTreeNode<T>* splitChild = insertInternal(node->children[bestIndex], box, triangle);

        // If the child node splits, add the new child node to the current node
        if (splitChild)
        {
            // If the current node becomes full, split it and return the new split node
            node->addEntry(getBoundingBox(splitChild), Triangle<T>{}, splitChild);

            if (node->isFull())
            {
                return quadraticSplitNode(node);
            }
        }

        // No split needed, therefore return "nullptr"
        return nullptr;
    }

    // Quadratic Node Splitting Algorithm with Volume Caching
    RTreeNode<T>* quadraticSplitNode(RTreeNode<T>* node)
    {
        size_t numEntries = node->entries.size();

        // No split needed if too few entries
        if (numEntries < 2) return nullptr;

        // New node to hold split entries
        RTreeNode<T>* newNode = new RTreeNode<T>(node->isLeaf);

        // Pre-compute volumes for all bounding boxes to avoid recomputing during split
        vector<double> volumes(numEntries);
        for (size_t i = 0; i < numEntries; ++i)
		{
            volumes[i] = node->entries[i].volume();
        }

        // Pick Seeds (choose two entries that are the most wasteful to group together)
        size_t seed1 = 0, seed2 = 1;
        int maxWaste = -1.0;

        for (size_t i = 0; i < numEntries; ++i)
		{
            for (size_t j = i + 1; j < numEntries; ++j)
			{
                BoundingBox3D<T> combined = node->entries[i];
                combined.expand(node->entries[j]);

                // Waste = dead space if grouped
                float waste = combined.volume() - volumes[i] - volumes[j];

                if (waste > maxWaste)
				{
                    maxWaste = waste;
                    seed1 = i;
                    seed2 = j;
                }
            }
        }

        // Mark which entries have been assigned already
        vector<bool> assigned(numEntries, false);
        assigned[seed1] = true;
        assigned[seed2] = true;

        // Create two initial groups with seeds
        vector<size_t> group1 = {seed1};
        vector<size_t> group2 = {seed2};

        BoundingBox3D<T> bbox1 = node->entries[seed1];
        BoundingBox3D<T> bbox2 = node->entries[seed2];
        float volume1 = volumes[seed1];
        float volume2 = volumes[seed2];

        // Entries still to assign
        size_t remaining = numEntries - 2;

        // Distribute the remaining entries
        while (remaining > 0) {

            // Force assignment if group size constraints require it
            // Group 1 must absorb all remaining entries
            if (group1.size() + remaining <= RTreeNode<T>::minEntries) {
                for (size_t i = 0; i < numEntries; ++i) {
                    if (!assigned[i]) {
                        group1.push_back(i);
                        bbox1.expand(node->entries[i]);
                        volume1 = bbox1.volume();
                        assigned[i] = true;
                        --remaining;
                    }
                }
                break;
            }

            // Group 2 must absorb all remaining entries
            if (group2.size() + remaining <= RTreeNode<T>::minEntries) {
                for (size_t i = 0; i < numEntries; ++i) {
                    if (!assigned[i]) {
                        group2.push_back(i);
                        bbox2.expand(node->entries[i]);
                        volume2 = bbox2.volume();
                        assigned[i] = true;
                        --remaining;
                    }
                }
                break;
            }

            // Pick the next best entry to assign
            int maxDiff = -1.0;
            size_t next = numEntries; // invalid
            bool assignToGroup1 = false;

            for (size_t i = 0; i < numEntries; ++i){
                if (assigned[i]) continue;

                // Calculate enlargement required if added to either group
                BoundingBox3D<T> expanded1 = bbox1;
                expanded1.expand(node->entries[i]);
                double enlarge1 = expanded1.volume() - volume1;

                BoundingBox3D<T> expanded2 = bbox2;
                expanded2.expand(node->entries[i]);
                double enlarge2 = expanded2.volume() - volume2;

                double diff = abs(enlarge1 - enlarge2);

                // Prefer the entry with the maximum penalty difference
                if (diff > maxDiff) {
                    maxDiff = diff;
                    next = i;
                    assignToGroup1 = (enlarge1 < enlarge2);
                }
            }

            // Assign the selected entry to the appropriate group
            if (assignToGroup1) {
                group1.push_back(next);
                bbox1.expand(node->entries[next]);
                volume1 = bbox1.volume();
            } else {
                group2.push_back(next);
                bbox2.expand(node->entries[next]);
                volume2 = bbox2.volume();
            }

            assigned[next] = true;
            --remaining;
        }

        // Reassign entries to nodes
        vector<BoundingBox3D<T>> newEntries;
        vector<RTreeNode<T>*> newChildren;
        vector<Triangle<T>> newTriangles;

        // Assign group1 entries back to the original node
        for (size_t i : group1) {
            newEntries.push_back(node->entries[i]);
            if (node->isLeaf)
                newTriangles.push_back(node->triangles[i]);
            else
                newChildren.push_back(node->children[i]);
        }

        // Assign group2 entries to the new node
        for (size_t i : group2) {
            newNode->entries.push_back(node->entries[i]);
            if (node->isLeaf)
                newNode->triangles.push_back(node->triangles[i]);
            else
                newNode->children.push_back(node->children[i]);
        }

        // Finalize changes
        node->entries = newEntries;
        node->triangles = newTriangles;
        node->children = newChildren;

        return newNode;
    }

    // Recursive function to perform a spatial join between two R-tree nodes
    // This version compares nodes from two trees, finds overlapping triangles, and stores them in `results`
    void spatialJoinInternal(RTreeNode<T>* node1, RTreeNode<T>* node2,
                         vector<pair<Triangle<T>, Triangle<T>>>& results) const
    {
        // Defensive check: null pointers should not be processed
        if (!node1 || !node2)
            return;

        // CASE 1: Both nodes are leaf nodes (contain actual triangle data)
        if (node1->isLeaf && node2->isLeaf)
        {
            // Compare all triangle pairs between the two nodes
            for (size_t i = 0; i < node1->entries.size(); ++i)
            {
                for (size_t j = 0; j < node2->entries.size(); ++j)
                {
                    const BoundingBox3D<T>& box1 = node1->entries[i];
                    const BoundingBox3D<T>& box2 = node2->entries[j];

                    // Check if their bounding boxes overlap
                    if (box1.intersects(box2))
                    {
                        const Triangle<T>& tri1 = node1->triangles[i];
                        const Triangle<T>& tri2 = node2->triangles[j];

                        // If bounding boxes intersect, perform accurate triangle-triangle intersection test
                        if (doTrianglesIntersect(tri1, tri2))
                        {
                            // If the triangles truly intersect, record the pair
                            results.emplace_back(tri1, tri2);
                        }
                    }
                }
            }
        }

        // CASE 2: At least one node is an internal node (contains children, not triangles)
        else
        {
            // Compare all child entries of both nodes
            for (size_t i = 0; i < node1->entries.size(); ++i)
            {
                for (size_t j = 0; j < node2->entries.size(); ++j)
                {
                    const BoundingBox3D<T>& box1 = node1->entries[i];
                    const BoundingBox3D<T>& box2 = node2->entries[j];

                    // Only recurse if bounding boxes of subtrees intersect
                    if (box1.intersects(box2))
                    {
                        // Determine the type of each node and recurse accordingly

                        if (!node1->isLeaf && !node2->isLeaf)
                        {
                            // Both nodes are internal — recurse on both children
                            spatialJoinInternal(node1->children[i], node2->children[j], results);
                        }
                        else if (!node1->isLeaf && node2->isLeaf)
                        {
                            // node1 is internal, node2 is leaf — descend only on node1
                            spatialJoinInternal(node1->children[i], node2, results);
                        }
                        else if (node1->isLeaf && !node2->isLeaf)
                        {
                            // node1 is leaf, node2 is internal — descend only on node2
                            spatialJoinInternal(node1, node2->children[j], results);
                        }
                    }
                }
            }
        }
    }

    // Recursively counts the total number of triangles in the R-Tree
    size_t countTrianglesRecursive(RTreeNode<T>* node) const
    {
        // Base case: null node
        if (!node) return 0;

        // Leaf node: return number of triangles stored
        if (node->isLeaf) return node->triangles.size();

        // Internal node: recursively count triangles in children
        size_t count = 0;
        for (auto* child : node->children) {
            count += countTrianglesRecursive(child);
        }

        return count;
    }
};

// Sorting Function for STR Bulk Loading
template <typename T>
void sortByAxis(vector<Triangle<T>>& triangles, char axis)
{
    auto getCentroid = [axis](const Triangle<T>& t) -> T
    {
        return (axis == 'x') ? (t.x1 + t.x2 + t.x3) / 3.0 :
               (axis == 'y') ? (t.y1 + t.y2 + t.y3) / 3.0 :
                               (t.z1 + t.z2 + t.z3) / 3.0;
    };

    sort(triangles.begin(), triangles.end(), [&](const Triangle<T>& a, const Triangle<T>& b)
    {
        return getCentroid(a) < getCentroid(b);
    });
}

// Main STR Bulk Loading Function
template <typename T>
void bulkLoadSTR(RTree<T>& tree, vector<Triangle<T>>& triangles)
{
    if (triangles.empty()) return;

    const int N = triangles.size();
    const int M = RTreeNode<T>::maxEntries;

    // Ensuring at least 1 slice
    const int S = max(1, static_cast<int>(sqrt(N)));

    // Sort by X-axis
    sortByAxis(triangles, 'x');

    // Create slices using block partitioning
    vector<vector<Triangle<T>>> slices;

    // Ceiling division
    int sliceSize = (N + S - 1) / S;
    for (int i = 0; i < N; i += sliceSize) {
        slices.emplace_back(triangles.begin() + i, triangles.begin() + min(i + sliceSize, N));
    }

    vector<RTreeNode<T>*> leaves;

    // Process each slice
    for (auto& slice : slices)
    {
        sortByAxis(slice, 'y');
        int G = max(1, static_cast<int>(sqrt(slice.size())));

        // Create groups using block partitioning
        vector<vector<Triangle<T>>> groups;
        int groupSize = (slice.size() + G - 1) / G;

        for (int i = 0; i < slice.size(); i += groupSize)
        {
            groups.emplace_back(slice.begin() + i, slice.begin() + min(i + groupSize, static_cast<int>(slice.size())));
        }

        // Process each group
        for (auto& group : groups)
        {
            sortByAxis(group, 'z');

            // Create a new leaf node
            RTreeNode<T>* leafNode = new RTreeNode<T>(true);
            for (auto& triangle : group)
            {
                leafNode->addEntry(triangle.getBoundingBox(), triangle);
            }
            leaves.push_back(leafNode);
        }
    }

    // Build the tree from leaves upwards
    while (leaves.size() > 1)
    {
        vector<RTreeNode<T>*> parents;
        for (size_t i = 0; i < leaves.size(); i += M)
        {
            RTreeNode<T>* parent = new RTreeNode<T>(false);
            for (size_t j = i; j < i + M && j < leaves.size(); ++j)
            {
                parent->addEntry(tree.getBoundingBox(leaves[j]), {}, leaves[j]);
            }
            parents.push_back(parent);
        }
        leaves = parents;
    }

    // Set the final root node
    tree.setRoot(leaves.front());
}

// Function to load triangles from an OBJ file
template <typename T>
vector<Triangle<T>> loadTrianglesFromOBJ(const string& filename) {

    // Final list of loaded triangles
    vector<Triangle<T>> triangles;

    // Temporarily stores vertex coordinates (x, y, z)
    vector<array<T, 3>> vertices;

    // Open the file for reading
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Could not open OBJ file: " << filename << endl;

        // Return empty if failed to open
        return triangles;
    }

    string line;

    // Read file line by line
    while (getline(file, line)) {

        // Skip empty lines or comments
        if (line.empty() || line[0] == '#') continue;

        istringstream ss(line);
        string prefix;

        // Read the first token (vertex 'v' or face 'f')
        ss >> prefix;

        // Vertex line
        if (prefix == "v") {
            T x, y, z;

            // Try reading three floats
            if (!(ss >> x >> y >> z)) {
                cerr << "Warning: Malformed vertex line in " << filename << ": " << line << endl;

                // If malformed, skip this line
                continue;
            }

            // Store vertex
            vertices.push_back(array<T, 3>{x, y, z});
        }

        // Face line
        else if (prefix == "f") {

            // To store vertex indices for this face
            vector<int> indices;
            string token;

            // Parse all vertex indices on this face line
            while (ss >> token) {
                istringstream token_ss(token);
                string vi_str;

                // Extract vertex index before '/' (ignore texture/normal)
                getline(token_ss, vi_str, '/');

                try {

                    // Convert to 0-based index
                    int vi = stoi(vi_str) - 1;
                    indices.push_back(vi);
                } catch (const invalid_argument& e) {
                    cerr << "Warning: Invalid face index in line: " << line << endl;

                    // If invalid, clear this face and skip
                    indices.clear();
                    break;
                } catch (const out_of_range& e) {
                    cerr << "Warning: Out of range face index in line: " << line << endl;
                    indices.clear();
                    break;
                }
            }

            // If the face is invalid or too small, skip it
            if (indices.size() < 3) {
                cerr << "Warning: Skipping malformed face in " << filename << ": " << line << endl;
                continue;
            }

            // Triangulate the polygon using a fan triangulation
            // (assumes convex polygons — splits (v0,v1,v2), (v0,v2,v3), etc.)
            for (size_t i = 1; i + 1 < indices.size(); ++i) {
                int idx0 = indices[0];
                int idx1 = indices[i];
                int idx2 = indices[i + 1];

                // Bounds check to avoid invalid memory access
                if (idx0 < 0 || idx1 < 0 || idx2 < 0 ||
                    idx0 >= static_cast<int>(vertices.size()) ||
                    idx1 >= static_cast<int>(vertices.size()) ||
                    idx2 >= static_cast<int>(vertices.size())) {
                    cerr << "Error: Face index out of bounds in " << filename << ": " << line << endl;

                    // Skip invalid triangle
                    continue;
                }

                // Retrieve actual vertex coordinates
                const auto& v0 = vertices[idx0];
                const auto& v1 = vertices[idx1];
                const auto& v2 = vertices[idx2];

                // Create a Triangle and add it to the result
                triangles.push_back({
                    v0[0], v0[1], v0[2],
                    v1[0], v1[1], v1[2],
                    v2[0], v2[1], v2[2]
                });
            }
        }
    }

    // Return all parsed triangles
    return triangles;
}

template<typename T>
bool trianglesEqual(const Triangle<T>& a, const Triangle<T>& b) {
    return a.x1 == b.x1 && a.y1 == b.y1 && a.z1 == b.z1 &&
           a.x2 == b.x2 && a.y2 == b.y2 && a.z2 == b.z2 &&
           a.x3 == b.x3 && a.y3 == b.y3 && a.z3 == b.z3;
}

template<typename T>
void writeVisualisedOverlapOBJWithColours(
    const vector<Triangle<T>>& meshA,
    const vector<Triangle<T>>& meshB,
    const vector<pair<Triangle<T>, Triangle<T>>>& overlaps,
    const string& objFilename,
    const string& mtlFilename)
{
    ofstream objFile(objFilename);
    ofstream mtlFile(mtlFilename);

    if (!objFile || !mtlFile) {
        cerr << "Failed to open output files.\n";
        return;
    }

    // Prepare .mtl file
    // Grey colouring (default)
    mtlFile << "newmtl mat_default\nKd 0.8 0.8 0.8\n\n";

    // Red colouring
    mtlFile << "newmtl mat_overlapA\nKd 1.0 0.0 0.0\n\n";

    // Blue colouring
    mtlFile << "newmtl mat_overlapB\nKd 0.0 0.0 1.0\n\n";

    mtlFile.close();
    objFile << "mtllib " << mtlFilename << "\n";

    vector<tuple<T, T, T>> vertices;
    vector<pair<int, string>> faces;

    // Create fast lookup sets
    unordered_set<size_t> overlapIndicesA;
    unordered_set<size_t> overlapIndicesB;

    for (const auto& pair : overlaps) {
        const auto& a = pair.first;
        const auto& b = pair.second;
        for (size_t i = 0; i < meshA.size(); ++i)
            if (trianglesEqual<T>(meshA[i], a)) overlapIndicesA.insert(i);
        for (size_t i = 0; i < meshB.size(); ++i)
            if (trianglesEqual<T>(meshB[i], b)) overlapIndicesB.insert(i);
    }

    // Add all meshA triangles
    for (size_t i = 0; i < meshA.size(); ++i) {
        const auto& t = meshA[i];
        int baseIdx = vertices.size() + 1;

        vertices.push_back({t.x1, t.y1, t.z1});
        vertices.push_back({t.x2, t.y2, t.z2});
        vertices.push_back({t.x3, t.y3, t.z3});

        string mat = (overlapIndicesA.count(i) > 0) ? "mat_overlapA" : "mat_default";
        faces.push_back({baseIdx, mat});
    }

    // Add all meshB triangles
    for (size_t i = 0; i < meshB.size(); ++i) {
        const auto& t = meshB[i];
        int baseIdx = vertices.size() + 1;

        vertices.push_back({t.x1, t.y1, t.z1});
        vertices.push_back({t.x2, t.y2, t.z2});
        vertices.push_back({t.x3, t.y3, t.z3});

        string mat = (overlapIndicesB.count(i) > 0) ? "mat_overlapB" : "mat_default";
        faces.push_back({baseIdx, mat});
    }

    // Write vertices to OBJ file (always use double precision for output)
    for (const auto& vertex : vertices) {
        double x = static_cast<double>(get<0>(vertex));
        double y = static_cast<double>(get<1>(vertex));
        double z = static_cast<double>(get<2>(vertex));
        objFile << "v " << x << " " << y << " " << z << "\n";
    }

    // Write faces with material groups
    string currentMat = "";
    for (const auto& face : faces) {
        const string& mat = face.second;
        int baseIdx = face.first;
        if (mat != currentMat) {
            objFile << "usemtl " << mat << "\n";
            currentMat = mat;
        }
        objFile << "f " << baseIdx << " " << (baseIdx + 1) << " " << (baseIdx + 2) << "\n";
    }

    objFile.close();
    cout << "Wrote " << overlaps.size() << " overlapping pairs to " << objFilename << endl;
}

// Utility to calculate the average utilisation of nodes in our R-Tree
template <typename T>
float getAverageNodeUtilisation(const RTree<T>& tree) {
    int totalEntries = 0;
    int totalNodes = 0;

    // Lambda to traverse the tree and accumulate data
    function<void(RTreeNode<T>*)> traverse = [&](RTreeNode<T>* node) {
        if (!node) return;

        totalEntries += node->entries.size();
        totalNodes++;

        // Recursively visit children
        for (auto* child : node->children) {
            traverse(child);
        }
    };

    // Start from the root of the tree
    traverse(tree.getRoot());

    // Return the average number of entries per node
    return totalNodes > 0 ? static_cast<T>(totalEntries) / totalNodes : 0.0f;
}

// Utility to recursively compute the depth of the tree
template<typename T>
int getTreeDepth(const RTreeNode<T>* node) {
    if (!node) return 0;
    if (node->isLeaf) return 1;

    int maxDepth = 0;
    for (const auto* child : node->children) {
        int childDepth = getTreeDepth(child);
        if (childDepth > maxDepth) maxDepth = childDepth;
    }
    return maxDepth + 1;
}

template<typename T>
int getTreeDepth(const RTree<T>& tree) {
    return getTreeDepth(tree.getRoot());
}


// Utility to offset a triangle in-place
template <typename T>
void applyOffsetToTriangle(Triangle<T>& tri, T dx, T dy, T dz)
{
    tri.x1 += dx; tri.y1 += dy; tri.z1 += dz;
    tri.x2 += dx; tri.y2 += dy; tri.z2 += dz;
    tri.x3 += dx; tri.y3 += dy; tri.z3 += dz;
}

template <typename T>
bool doTrianglesIntersect(const Triangle<T>& t1, const Triangle<T>& t2)
{
    return true;
}

// Main is used to load our test file and output results from our R-Tree
int main()
{
    // Load two instances of the mesh
    // The mesh we are testing with, "cdp-test-7.obj", contains 87,018 triangles and 46,800 vertices
    vector<Triangle<float>> trianglesA = loadTrianglesFromOBJ<float>("cdp-test-7.obj");
    vector<Triangle<float>> trianglesB = loadTrianglesFromOBJ<float>("cdp-test-7.obj");

    // Offset triangles in sample B to create partial overlap scenario
    // Every 1000th triangle remains in the same position to ensure some overlap
    // This creates a scenario where there is a mix of overlapping and non-overlapping triangles between the two sets.
    for (size_t i = 0; i < trianglesB.size(); ++i) {
        if (i % 1000 == 0) {
            applyOffsetToTriangle(trianglesB[i], 0.0f, 0.0f, 0.0f);
        } else {
            applyOffsetToTriangle(trianglesB[i], 5.0f, 5.0f, 5.0f);
        }
    }

    BoundingBox3D<float> boxA = trianglesA[0].getBoundingBox();
    BoundingBox3D<float> boxB = trianglesB[0].getBoundingBox();

    cout << "Sample A Box MinX: " << boxA.minX << ", MaxX: " << boxA.maxX << endl;  
    cout << "Sample B Box MinX: " << boxB.minX << ", MaxX: " << boxB.maxX << endl;  
    
    // Output text files to store data for analysis and plotting.
    // Each file will contain results for different metrics as we vary the bytes-per-page (node capacity) of the R-Tree.
    // Insertion times, query times, tree depths, node utilisations, and overlap counts.
    // It can be run multiple times (changing the file names) to gather data for analysis and plotting.
    ofstream insertOut("cpu_insertion_time_noSTR_1.txt");   
    ofstream strInsertOut("cpu_insertion_time_1.txt");  
    ofstream queryOut("cpu_query_time_10.txt"); 
    ofstream depthOutNonSTR("cpu_depth_noSTR_1.txt");   
    ofstream depthOutSTR("cpu_depth_1.txt");    
    ofstream strUtilOut("cpu_utilisation_9.txt");   
    ofstream strOverlapOut("cpu_overlap_9.txt");

    insertOut << "BytesPerPage CPU_Insertion_Time_A_ms CPU_Insertion_Time_B_ms\n";
    strInsertOut << "BytesPerPage CPU_BulkInsert_Time_A_ms CPU_BulkInsert_Time_B_ms\n";
    queryOut << "BytesPerPage CPU_SpatialJoin_Time_ms OverlapCount\n";
    depthOutNonSTR << "BytesPerPage Tree1Depth Tree2Depth\n";
    depthOutSTR << "BytesPerPage Tree1Depth Tree2Depth\n";

    strUtilOut << "BytesPerPage Utilisation_Tree1 Utilisation_Tree2\n";
    strOverlapOut << "BytesPerPage Overlap_Tree1 Overlap_Tree2\n";

    vector<int> pageSizes = {128, 256, 512, 1024, 2048, 4096, 8192};

    for (int pageSize : pageSizes)
    {
        cout << "Bytes per Page: " << pageSize << "\n";

        // --------- Non-STR Insertion ----------
        RTree<float> treeNonSTR1, treeNonSTR2;
        treeNonSTR1.setMaxEntries(pageSize);
        treeNonSTR2.setMaxEntries(pageSize);

        auto startInsertA = chrono::steady_clock::now();
        for (const auto& tri : trianglesA) treeNonSTR1.insert(tri);
        auto endInsertA = chrono::steady_clock::now();
        auto insertDurationA = chrono::duration_cast<chrono::milliseconds>(endInsertA - startInsertA);

        auto startInsertB = chrono::steady_clock::now();
        for (const auto& tri : trianglesB) treeNonSTR2.insert(tri);
        auto endInsertB = chrono::steady_clock::now();
        auto insertDurationB = chrono::duration_cast<chrono::milliseconds>(endInsertB - startInsertB);

        cout << "  [Non-STR Insertion]\n";
        cout << "    -> CPU Insertion Time A: " << insertDurationA.count() << " ms\n";
        cout << "    -> CPU Insertion Time B: " << insertDurationB.count() << " ms\n";
        cout << "    -> Tree1 Depth: " << getTreeDepth(treeNonSTR1) << "\n";
        cout << "    -> Tree2 Depth: " << getTreeDepth(treeNonSTR2) << "\n";

        insertOut << pageSize << " " << insertDurationA.count() << " " << insertDurationB.count() << "\n";
        depthOutNonSTR << pageSize << " " << getTreeDepth(treeNonSTR1) << " " << getTreeDepth(treeNonSTR2) << "\n";

        // ---------- STR Bulk Loading ----------
        RTree<float> tree1, tree2;
        tree1.setMaxEntries(pageSize);
        tree2.setMaxEntries(pageSize);

        auto startBulkA = chrono::steady_clock::now();
        bulkLoadSTR(tree1, trianglesA);
        auto endBulkA = chrono::steady_clock::now();
        auto bulkDurationA = chrono::duration_cast<chrono::milliseconds>(endBulkA - startBulkA);

        auto startBulkB = chrono::steady_clock::now();
        bulkLoadSTR(tree2, trianglesB);
        auto endBulkB = chrono::steady_clock::now();
        auto bulkDurationB = chrono::duration_cast<chrono::milliseconds>(endBulkB - startBulkB);

        cout << "  [STR Insertion]\n";
        cout << "    -> CPU Insertion Time A: " << bulkDurationA.count() << " ms\n";
        cout << "    -> CPU Insertion Time B: " << bulkDurationB.count() << " ms\n";
        cout << "    -> Tree1 Depth: " << getTreeDepth(tree1) << "\n";
        cout << "    -> Tree2 Depth: " << getTreeDepth(tree2) << "\n";

        strInsertOut << pageSize << " " << bulkDurationA.count() << " " << bulkDurationB.count() << "\n";
        depthOutSTR << pageSize << " " << getTreeDepth(tree1) << " " << getTreeDepth(tree2) << "\n";

        // ---------- Spatial Join ----------
        vector<pair<Triangle<float>, Triangle<float>>> joinResults;
        auto startJoin = chrono::steady_clock::now();
        tree1.spatialJoin(tree2, joinResults);
        auto endJoin = chrono::steady_clock::now();
        auto joinDuration = chrono::duration_cast<chrono::milliseconds>(endJoin - startJoin);

        cout << "  -> Tree1 Triangles: " << tree1.countTriangles()
             << ", Tree2 Triangles: " << tree2.countTriangles() << endl;
        cout << "  -> Spatial Join Time: " << joinDuration.count()
             << " ms -> Overlaps: " << joinResults.size() << "\n";

        queryOut << pageSize << " " << joinDuration.count() << " " << joinResults.size() << "\n";

        writeVisualisedOverlapOBJWithColours(trianglesA, trianglesB, joinResults, "collision.obj", "collision.mtl");

        // Node utilisation and node overlap variables
        float utilTree1 = getAverageNodeUtilisation(tree1);
        float utilTree2 = getAverageNodeUtilisation(tree2);

        strUtilOut << pageSize << " " << utilTree1 << " " << utilTree2 << "\n";
    }

    // Close all files
    insertOut.close();
    strInsertOut.close();
    queryOut.close();
    depthOutNonSTR.close();
    depthOutSTR.close();
    strUtilOut.close();

    if (boxA.intersects(boxB)) {
        cout << "Box A: "; boxA.printBox();
        cout << "\nBox B: "; boxB.printBox();
        cout << endl;
    }

    return 0;
}
