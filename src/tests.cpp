#ifndef UNITY_H
#define UNITY_H
#include "unity.h"
#endif

#include "code.hpp"
#include <cstdio>
#include <fstream>
#include <string>

// The sample tree used in many tests:  10 (left 5 (left 3, right 7), right 20)
// Build it with setRoot / addLeft / addRight.
// Temporary files: choose a file name, and remove it at the end with std::remove(name).

// ============================================================
// PART 1 Tests: text views
// ============================================================

/// Create an EMPTY BinaryTree.
/// Verify that formatSideways(), formatLevelOrder() and formatDfs() all return "".
void test_format_empty_tree_is_empty_string(void)
{
    BinaryTree tree;
    TEST_ASSERT_EQUAL_STRING("", tree.formatSideways().c_str());
    TEST_ASSERT_EQUAL_STRING("", tree.formatLevelOrder().c_str());
    TEST_ASSERT_EQUAL_STRING("", tree.formatDfs().c_str());
}

/// A tree with ONLY the root 42.
/// Verify formatSideways() returns "--> 42\n".
void test_format_sideways_single_node(void)
{
    BinaryTree tree;
    tree.setRoot(42);
    TEST_ASSERT_EQUAL_STRING("--> 42\n", tree.formatSideways().c_str());
}

/// Build the sample tree.
/// Verify formatLevelOrder() returns "10\n5 20\n3 7\n".
void test_format_level_order_levels(void)
{
    BinaryTree tree;
    tree.setRoot(10);
    tree.addLeft(tree.getRoot(), 5);
    tree.addRight(tree.getRoot(), 20);
    tree.addLeft(const_cast<TreeNode *>(tree.getRoot()->getLeft()), 3);
    tree.addRight(const_cast<TreeNode *>(tree.getRoot()->getLeft()), 7);
    TEST_ASSERT_EQUAL_STRING("10\n5 20\n3 7\n", tree.formatLevelOrder().c_str());
}

/// Build the sample tree.
/// Verify formatDfs() returns "10 5 3 7 20\n".
void test_format_dfs_preorder(void)
{
    BinaryTree tree;
    tree.setRoot(10);
    tree.addLeft(tree.getRoot(), 5);
    tree.addRight(tree.getRoot(), 20);
    tree.addLeft(const_cast<TreeNode *>(tree.getRoot()->getLeft()), 3);
    tree.addRight(const_cast<TreeNode *>(tree.getRoot()->getLeft()), 7);
    TEST_ASSERT_EQUAL_STRING("10 5 3 7 20\n", tree.formatDfs().c_str());
}

// ============================================================
// PART 2 Tests: binary files
// ============================================================

/// Build the sample tree. save() it to a file, then restore it with BinaryTree loaded(filename).
/// Verify loaded.size() is 5 and loaded.preorder() and loaded.inorder() equal those of the original.
/// Remove the file at the end.
void test_save_and_load_roundtrip(void)
{
    BinaryTree tree;
    tree.setRoot(10);
    tree.addLeft(tree.getRoot(), 5);
    tree.addRight(tree.getRoot(), 20);
    tree.addLeft(const_cast<TreeNode *>(tree.getRoot()->getLeft()), 3);
    tree.addRight(const_cast<TreeNode *>(tree.getRoot()->getLeft()), 7);

    const char *filename = "roundtrip_test.bin";
    tree.save(filename);

    BinaryTree loaded(filename);
    TEST_ASSERT_EQUAL_INT(5, loaded.size());

    const std::vector<int> originalPreorder = tree.preorder();
    const std::vector<int> loadedPreorder = loaded.preorder();
    TEST_ASSERT_EQUAL_INT_ARRAY(originalPreorder.data(), loadedPreorder.data(), 5);

    const std::vector<int> originalInorder = tree.inorder();
    const std::vector<int> loadedInorder = loaded.inorder();
    TEST_ASSERT_EQUAL_INT_ARRAY(originalInorder.data(), loadedInorder.data(), 5);

    std::remove(filename);
}

/// Save an EMPTY tree and load it back.
/// Verify the loaded tree is empty() and its size() is 0. Remove the file.
void test_save_and_load_empty_tree(void)
{
    BinaryTree tree;
    const char *filename = "empty_test.bin";
    tree.save(filename);

    BinaryTree loaded(filename);
    TEST_ASSERT_TRUE(loaded.empty());
    TEST_ASSERT_EQUAL_INT(0, loaded.size());

    std::remove(filename);
}

/// Try to construct a BinaryTree from a file that does not exist.
/// Verify that TreeFileError is thrown (use try / catch and a bool flag).
void test_load_missing_file_throws(void)
{
    const char *filename = "missing_test.bin";
    std::remove(filename);

    bool threw = false;
    try
    {
        BinaryTree loaded(filename);
    }
    catch (const TreeFileError &)
    {
        threw = true;
    }

    TEST_ASSERT_TRUE(threw);
}

/// Create a file with std::ofstream (binary) that holds the 4 bytes "XXXX", then a std::int32_t 0
/// and a 0 byte (use write(), not <<). Try to construct a BinaryTree from it.
/// Verify that TreeFileError is thrown. Remove the file.
void test_load_wrong_magic_throws(void)
{
    const char *filename = "wrong_magic_test.bin";

    {
        std::ofstream file(filename, std::ios::binary);
        file.write("XXXX", 4);
        std::int32_t zero = 0;
        file.write(reinterpret_cast<const char *>(&zero), sizeof(zero));
        char isNull = 0;
        file.write(&isNull, sizeof(isNull));
    }

    bool threw = false;
    try
    {
        BinaryTree loaded(filename);
    }
    catch (const TreeFileError &)
    {
        threw = true;
    }

    TEST_ASSERT_TRUE(threw);
    std::remove(filename);
}
