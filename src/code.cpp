// ============================================================
// CSCI 232 Assignment 08 – Binary Tree: Text Views and Binary Files
// Student Implementation
// ============================================================

#include "code.hpp"
#include <cstring>
#include <format>
#include <queue>
#include <stack>

// Uncomment the author block below and fill in your name:

std::string AUTHOR_NAME       = "Sebastian Cardullo";
std::string AUTHOR_AUTHORSHIP = "I acknowledge that I have worked on this "
"assignment independently, except where explicitly noted and referenced. "
"Any collaboration or use of external resources has been properly cited. "
"I am fully aware of the consequences of academic dishonesty and agree "
"to abide by the university's academic integrity policy.";

// ===== BEGIN PART 1 (do not remove this marker) =====
// ============================================================
// PART 1: Text views of the tree
// ============================================================
// Return std::string, never print. Build text with std::format, std::to_string and +=.

/// Public entry point: check indent, create the result string, call sidewaysFrom.
/// Throws std::invalid_argument if indent is negative.
std::string BinaryTree::formatSideways(int indent) const
{
    if (indent < 0)
    {
        throw std::invalid_argument("Indent cannot be negative");
    }
    std::string result;
    sidewaysFrom(rootPtr, 0, indent, result);
    return result;
}

/// Recursive helper: right subtree first, then the node, then the left subtree.
/// A node at depth 'depth' is printed as  (depth * indent spaces) + "--> " + value + "\n".
void BinaryTree::sidewaysFrom(const TreeNode *node, int depth, int indent, std::string &out)
{
    if (node == nullptr)
    {
        return;
    }

    // Process right subtree first
    sidewaysFrom(node->rightPtr, depth + 1, indent, out);

    // Print current node
    out += std::string(depth * indent, ' ') + "--> " + std::to_string(node->value) + "\n";

    // Process left subtree
    sidewaysFrom(node->leftPtr, depth + 1, indent, out);
}

/// One line per level, values separated by ONE space. Use std::queue<const TreeNode *>.
/// Hint: at the start of every level, q.size() is the number of nodes on that level.
/// Skeleton:  push the root; while the queue is not empty: levelSize = q.size();
///            repeat levelSize times: take the front, pop it, append its value to the line,
///            push its left and right child (when they exist); then append the line and '\n'.
std::string BinaryTree::formatLevelOrder() const
{
    if (rootPtr == nullptr)
    {
        return "";
    }

    std::string result;
    std::queue<const TreeNode *> q;
    q.push(rootPtr);

    while (!q.empty())
    {
        int levelSize = q.size();
        std::string line;

        for (int i = 0; i < levelSize; ++i)
        {
            const TreeNode *node = q.front();
            q.pop();

            line += std::to_string(node->value);
            if (i < levelSize - 1)
            {
                line += " ";
            }

            if (node->leftPtr != nullptr)
            {
                q.push(node->leftPtr);
            }
            if (node->rightPtr != nullptr)
            {
                q.push(node->rightPtr);
            }
        }

        result += line + "\n";
    }

    return result;
}

/// Preorder in ONE line, values separated by ONE space. Use std::stack<const TreeNode *>.
/// Skeleton: the same loop as the level order, with a stack: take the top, pop it, append its
/// value, push the RIGHT child, then push the LEFT child (LIFO: the left one comes out first).
std::string BinaryTree::formatDfs() const
{
    if (rootPtr == nullptr)
    {
        return "";
    }

    std::string result;
    std::stack<const TreeNode *> s;
    s.push(rootPtr);

    while (!s.empty())
    {
        const TreeNode *node = s.top();
        s.pop();

        result += std::to_string(node->value) + " ";

        if (node->rightPtr != nullptr)
        {
            s.push(node->rightPtr);
        }
        if (node->leftPtr != nullptr)
        {
            s.push(node->leftPtr);
        }
    }

    // Remove the trailing space
    if (!result.empty())
    {
        result.back() = '\n';
    }

    return result;
}
// ===== END PART 1 (do not remove this marker) =====

// ===== BEGIN PART 2 (do not remove this marker) =====
// ============================================================
// PART 2: Binary serialization (write / read, no << and no >>)
// ============================================================

/// Writes ONE position: a 0 byte for a missing child, or a 1 byte + the value (std::int32_t)
/// + the left subtree + the right subtree. Recursive, preorder.
void BinaryTree::writeNode(const TreeNode *node, std::ofstream &out)
{
    if (node == nullptr)
    {
        char marker = 0;
        out.write(&marker, sizeof(marker));
        return;
    }

    char marker = 1;
    out.write(&marker, sizeof(marker));

    std::int32_t value = node->value;
    out.write(reinterpret_cast<const char *>(&value), sizeof(value));

    writeNode(node->leftPtr, out);
    writeNode(node->rightPtr, out);
}

/// Opens the file (std::ios::binary), writes kMagic, the count as std::int32_t, then the body.
/// Throws TreeFileError if the file cannot be opened or if writing fails (flush, then check the stream).
void BinaryTree::save(const std::string &filename) const
{
    std::ofstream out(filename, std::ios::binary);
    if (!out)
    {
        throw TreeFileError("Failed to open file for writing: " + filename);
    }

    // Write the magic header
    out.write(kMagic, sizeof(kMagic));

    // Write the count
    std::int32_t nodeCount = static_cast<std::int32_t>(count);
    out.write(reinterpret_cast<const char *>(&nodeCount), sizeof(nodeCount));

    // Write the tree body
    writeNode(rootPtr, out);

    // Flush and check for errors
    out.flush();
    if (!out)
    {
        throw TreeFileError("Failed to write to file: " + filename);
    }
}

/// Reads ONE position into 'slot'. Check the stream after EVERY read. Reject a marker that is
/// neither 0 nor 1 and a body with more nodes than announced. Link the new node into the tree
/// (slot = node) BEFORE reading its children, and set its parentPtr.
void BinaryTree::readNode(std::ifstream &in, TreeNode *parentPtr, TreeNode *&slot,
                          std::int32_t &nodesRead, std::int32_t expectedCount)
{
    char marker;
    in.read(&marker, sizeof(marker));
    if (!in)
    {
        throw TreeFileError("Failed to read from file");
    }

    if (marker == 0)
    {
        slot = nullptr;
        return;
    }
    else if (marker != 1)
    {
        throw TreeFileError("Invalid marker in file");
    }

    std::int32_t value;
    in.read(reinterpret_cast<char *>(&value), sizeof(value));
    if (!in)
    {
        throw TreeFileError("Failed to read node value from file");
    }

    slot = new TreeNode(value);
    slot->parentPtr = parentPtr;
    nodesRead++;

    if (nodesRead > expectedCount)
    {
        throw TreeFileError("More nodes than expected in file");
    }

    readNode(in, slot, slot->leftPtr, nodesRead, expectedCount);
    readNode(in, slot, slot->rightPtr, nodesRead, expectedCount);
}

/// Restoring constructor. Open the file, check the magic and the count, read the body with
/// readNode, check that nodesRead equals the announced count. Any problem: throw TreeFileError.
/// A half-built tree must be destroyed (try / catch (...) { destroy(newRoot); throw; }).
BinaryTree::BinaryTree(const std::string &filename) : rootPtr(nullptr), count(0)
{
    std::ifstream in(filename, std::ios::binary);
    if (!in)
    {
        throw TreeFileError("Failed to open file for reading: " + filename);
    }

    char magic[4];
    in.read(magic, sizeof(magic));
    if (!in || std::memcmp(magic, kMagic, sizeof(kMagic)) != 0)
    {
        throw TreeFileError("Invalid magic header in file: " + filename);
    }

    std::int32_t nodeCount;
    in.read(reinterpret_cast<char *>(&nodeCount), sizeof(nodeCount));
    if (!in || nodeCount < 0 || nodeCount > kMaxNodes)
    {
        throw TreeFileError("Invalid node count in file: " + filename);
    }

    TreeNode *newRoot = nullptr;
    std::int32_t nodesRead = 0;
    try
    {
        readNode(in, nullptr, newRoot, nodesRead, nodeCount);
        if (nodesRead != nodeCount)
        {
            throw TreeFileError("Node count mismatch in file: " + filename);
        }
        rootPtr = newRoot;
        count = static_cast<std::size_t>(nodeCount);
    }
    catch (...)
    {
        destroy(newRoot);
        throw;
    }
}
// ===== END PART 2 (do not remove this marker) =====
