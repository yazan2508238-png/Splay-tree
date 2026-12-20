#pragma once
#ifndef TREE_H
#define TREE_H

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

// Your SplayTree<DataType>, with Tree.h and Tree.cpp merged into this one file.
// (A class template's member functions must be visible wherever the class is used,
// so they cannot live in a separate .cpp that is compiled on its own.)
//
// Every change made for the GUI or to fix a bug is marked with a comment starting
// "GUI:" or "FIX:".

template <typename DataType>
class SplayTree {
public:
	// FIX: SplayNode was a private class with private members, so SplayTree could not
	// touch node->data / node->left / node->right. Now public (also lets the GUI read the shape).
	class SplayNode {
	public:
		DataType data;
		SplayNode* left;
		SplayNode* right;

		SplayNode()
			: left(0), right(0)
		{}

		SplayNode(const DataType& item)
			: data(item), left(0), right(0)
		{
		}
	};

	typedef SplayNode* SplayNodePtr;

	// GUI: called after every visible step with a message and the key to highlight (or null).
	typedef std::function<void(const std::string&, const DataType*)> StepHook;

	SplayTree();
	~SplayTree();
	bool empty() const;
	bool search(const DataType& item);
	inline void insert(const DataType& item);
	void remove(const DataType& item);
	void inorder(std::ostream& out) const;

	// GUI: small helpers used by the visualizer.
	void clear() { destroyTree(myRoot); }
	const SplayNode* root() const { return myRoot; }
	void setStepHook(StepHook hook) { myHook = std::move(hook); }

private:
	void destroyTree(SplayNodePtr& subtree);

	void search2(const DataType& item, SplayNodePtr& parent,
		SplayNodePtr& locptr, bool& found);

	inline bool searchReq(const DataType& item) const;
	bool searchReqAux(const DataType& item,
		SplayNodePtr locptr) const;

	inline void insertReq(const DataType& item);
	void insertReqAux(const DataType& item,
		SplayNodePtr& locptr);

	void inorderAux(std::ostream& out, SplayNodePtr subtree) const;

	SplayNodePtr leftRotate(SplayNodePtr& locptr);

	SplayNodePtr rightRotate(SplayNodePtr& locptr);


	SplayNodePtr splay(const DataType& item, SplayNodePtr& locptr);

	SplayNodePtr myRoot;

	// GUI: step hook and helpers to build its messages.
	StepHook myHook;

	static std::string str(const DataType& value)
	{
		std::ostringstream s;
		s << value;
		return s.str();
	}

	void notify(const std::string& msg, const DataType* focus = 0) const
	{
		if (myHook)
			myHook(msg, focus);
	}
};


template <typename DataType>
SplayTree<DataType>::SplayTree()
	: myRoot(0)
{
}

template <typename DataType>
SplayTree<DataType>::~SplayTree()
{
	destroyTree(myRoot);
}


template <typename DataType>
void SplayTree<DataType>::destroyTree(SplayNodePtr& subtree)
{
	if (subtree != 0)
	{
		destroyTree(subtree->left);
		destroyTree(subtree->right);
		delete subtree;
		subtree = 0;
	}

	else
		return;
}

template <typename DataType>
bool SplayTree<DataType>::empty() const
{
	return myRoot == 0;
}


template <typename DataType>
bool SplayTree<DataType>::search(const DataType& item)
{
	// GUI: report an empty tree.
	if (empty())
	{
		notify("The tree is empty");
		return false;
	}

	SplayNodePtr locptr = myRoot,
		last = myRoot;	// FIX: remember the last node visited
	bool found = false;

	while (!found && locptr != 0)
	{
		last = locptr;
		if (item < locptr->data)
			locptr = locptr->left;
		else if (locptr->data < item)
			locptr = locptr->right;
		else
			found = true;
	}

	// FIX: search never splayed. A splay tree moves the accessed node to the root.
	// If the item is missing, the last node visited is splayed instead.
	if (found)
		notify("Found " + str(item) + ", splaying it to the root", &last->data);
	else
		notify(str(item) + " not found, splaying the last node visited (" + str(last->data) + ")", &last->data);

	splay(last->data, myRoot);

	return found;
}


template <typename DataType>
inline void SplayTree<DataType>::insert(const DataType& item)
{
	SplayNodePtr locptr = myRoot,
		parent = 0;

	bool found = false;

	while (!found && locptr != 0)
	{
		parent = locptr;
		if (item < locptr->data)
			locptr = locptr->left;
		else if (locptr->data < item)
			locptr = locptr->right;
		else
			found = true;
	}

	if (!found)
	{
		locptr = new SplayNode(item);
		if (parent == 0)
			myRoot = locptr;
		else if (item < parent->data)
			parent->left = locptr;
		else
			parent->right = locptr;

		// FIX: insert never splayed. The new node is splayed up to the root.
		if (parent == 0)
			notify("Inserted " + str(item) + " as the root", &item);
		else
		{
			notify("Inserted " + str(item) + " as a leaf, now splay it up", &item);
			splay(item, myRoot);
		}
	}

	else
	{
		std::cerr << "Item already in the tree\n";

		// FIX: an access to an existing key also splays it to the root.
		notify(str(item) + " already exists, splaying it to the root", &item);
		splay(item, myRoot);
	}
}

template <typename DataType>
void SplayTree<DataType>::remove(const DataType& item)
{
	bool found = false;
	SplayNodePtr locptr = 0,
		parent = 0;

	const std::string name = str(item);	// GUI: built now, before the tree changes

	search2(item, parent, locptr, found);

	if (!found)
	{
		std::cerr << "Item not found; deletion failed\n";
		notify(name + " not found, nothing to delete");
		return;
	}

	notify("Removing " + name, &locptr->data);

	if (locptr->left != 0 && locptr->right != 0)
	{
		SplayNodePtr temp = locptr->right;
		parent = locptr;

		while (temp->left != 0)
		{
			parent = temp;
			temp = temp->left;
		}

		locptr->data = temp->data;

		if (parent->left == temp)
			parent->left = temp->right;
		else
			parent->right = temp->right;

		delete temp;

		notify("Removed " + name + ", its in-order successor " + str(locptr->data) + " took its place", &locptr->data);
	}

	else
	{
		SplayNodePtr subtree = locptr->left;

		if (subtree == 0)
			subtree = locptr->right;

		if (parent == 0)
			myRoot = subtree;
		else if (parent->left == locptr)
			parent->left = subtree;
		else
			parent->right = subtree;

		delete locptr;

		notify("Removed " + name);
	}
}


template <typename DataType>
void SplayTree<DataType>::inorder(std::ostream& out) const
{
	inorderAux(out, myRoot);
}

template <typename DataType>
void SplayTree<DataType>::inorderAux(std::ostream& out, SplayNodePtr subtree) const
{
	if (subtree != 0)
	{
		inorderAux(out, subtree->left);
		out << subtree->data << " ";
		inorderAux(out, subtree->right);
	}
}

template <typename DataType>
void SplayTree<DataType>::search2(const DataType& item, SplayNodePtr& parent,
	SplayNodePtr& locptr, bool& found)
{
	locptr = myRoot;
	parent = 0;
	found = false;
	while (!found && locptr != 0)
	{
		if (item < locptr->data)
		{
			parent = locptr;
			locptr = locptr->left;
		}
		else if (locptr->data < item)
		{
			parent = locptr;
			locptr = locptr->right;
		}
		else
			found = true;
	}
}

template <typename DataType>
bool SplayTree<DataType>::searchReq(const DataType& item) const
{
	return searchReqAux(item, myRoot);
}

template <typename DataType>
bool SplayTree<DataType>::searchReqAux(const DataType& item, SplayNodePtr locptr) const
{
	if (locptr == 0)
		return false;
	if (item < locptr->data)
		return searchReqAux(item, locptr->left);
	if (locptr->data < item)
		return searchReqAux(item, locptr->right);
	return true;
}

template <typename DataType>
void SplayTree<DataType>::insertReq(const DataType& item)
{
	insertReqAux(item, myRoot);
}

template <typename DataType>
void SplayTree<DataType>::insertReqAux(const DataType& item, SplayNodePtr& locptr)
{
	if (locptr == 0)
		locptr = new SplayNode(item);
	else if (item < locptr->data)
		insertReqAux(item, locptr->left);
	else if (locptr->data < item)
		insertReqAux(item, locptr->right);
	else
		std::cerr << "Item already in the tree\n";
}

// FIX: the return type needs "typename" (it is a dependent name).
template <typename DataType>
typename SplayTree<DataType>::SplayNodePtr
SplayTree<DataType>::leftRotate(SplayNodePtr& locptr)
{
	SplayNodePtr temp = locptr->right;
	locptr->right = temp->left;
	temp->left = locptr;
	return temp;
}

// FIX: same "typename" fix as leftRotate.
template <typename DataType>
typename SplayTree<DataType>::SplayNodePtr
SplayTree<DataType>::rightRotate(SplayNodePtr& locptr)
{
	SplayNodePtr temp = locptr->left;
	locptr->left = temp->right;
	temp->right = locptr;
	return temp;
}


// FIX: this function called rotateRight / rotateLeft, which do not exist (the functions are
// named rightRotate / leftRotate), and it threw away what they return, so the tree was never
// actually changed. Each rotation result is now stored back into the pointer it came from.
// GUI: one notify() per zig / zig-zig / zig-zag, after its rotations are done.
template <typename DataType>
typename SplayTree<DataType>::SplayNodePtr
SplayTree<DataType>::splay(
	const DataType& item,
	SplayNodePtr& locptr)
{
	if (locptr == 0 || locptr->data == item)
		return locptr;

	// Item is in left subtree
	if (item < locptr->data)
	{
		if (locptr->left == 0)
			return locptr;

		const char* kind = "Zig";
		bool rotated = false;

		// Zig-Zig
		if (item < locptr->left->data)
		{
			kind = "Zig-zig";
			splay(item, locptr->left->left);
			locptr = rightRotate(locptr);
			rotated = true;
		}

		// Zig-Zag
		else if (locptr->left->data < item)
		{
			kind = "Zig-zag";
			splay(item, locptr->left->right);

			if (locptr->left->right != 0)
			{
				locptr->left = leftRotate(locptr->left);
				rotated = true;
			}
		}

		// Final rotation
		if (locptr->left != 0)
		{
			locptr = rightRotate(locptr);
			rotated = true;
		}

		if (rotated)
			notify(std::string(kind) + " on " + str(item), &item);

		return locptr;
	}

	// Item is in right subtree
	else
	{
		if (locptr->right == 0)
			return locptr;

		const char* kind = "Zig";
		bool rotated = false;

		// Zig-Zag
		if (item < locptr->right->data)
		{
			kind = "Zig-zag";
			splay(item, locptr->right->left);

			if (locptr->right->left != 0)
			{
				locptr->right = rightRotate(locptr->right);
				rotated = true;
			}
		}

		// Zig-Zig
		else if (locptr->right->data < item)
		{
			kind = "Zig-zig";
			splay(item, locptr->right->right);
			locptr = leftRotate(locptr);
			rotated = true;
		}

		// zig
		if (locptr->right != 0)
		{
			locptr = leftRotate(locptr);
			rotated = true;
		}

		if (rotated)
			notify(std::string(kind) + " on " + str(item), &item);

		return locptr;
	}

}

#endif // TREE_H
