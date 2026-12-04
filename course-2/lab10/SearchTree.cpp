#include "SearchTree.h"

#include <algorithm>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

// Читает сохранённую высоту узла, для отсутствующей связи возвращает 0.
// Суть: получить высоту поддерева за O(1), не обходя его узлы.
int SearchTree::cachedHeight(const Link& node)
{
  return node ? node->height : 0;
}

// Вычитает высоту правого поддерева из высоты левого по сохранённым значениям.
// Суть: определить, в какую сторону и насколько перевешивает узел.
int SearchTree::balanceFactor(const Node& node)
{
  return cachedHeight(node.left) - cachedHeight(node.right);
}

// Пересчитывает высоту существующего узла как максимум высот детей плюс один уровень.
// Суть: обновить высоту после изменения связей поддерева.
void SearchTree::updateHeight(Node& node)
{
  node.height = 1 + std::max(cachedHeight(node.left), cachedHeight(node.right));
}

// Поднимает левого ребёнка, переносит среднее поддерево и обновляет высоты снизу вверх.
// Суть: устранить левый перекос правым поворотом, сохранив порядок ключей и владение узлами.
void SearchTree::rotateRight(Link& node)
{
  // Сохраняем владельца левого ребёнка, который станет новым корнем поддерева.
  auto top = std::move(node->left);
  node->left = std::move(top->right); // Среднее поддерево остаётся между двумя ключами.
  updateHeight(*node);
  top->right = std::move(node);
  // Сначала обновлена высота опустившегося узла, теперь нового корня.
  updateHeight(*top);
  node = std::move(top);
}

// Поднимает правого ребёнка, переносит его левую ветвь и обновляет высоты изменённых узлов.
// Суть: устранить правый перекос левым поворотом без копирования и потери узлов.
void SearchTree::rotateLeft(Link& node)
{
  // Зеркальная передача связей, узлы не копируются и не освобождаются.
  auto top = std::move(node->right);
  node->right = std::move(top->left);
  updateHeight(*node);
  top->left = std::move(node);
  updateHeight(*top);
  node = std::move(top);
}

// Обновляет высоту и по знаку перекоса выбирает одиночный или двойной поворот.
// Суть: восстановить допустимую разницу высот детей текущего узла AVL.
void SearchTree::balance(Link& node)
{
  updateHeight(*node);
  const int factor = balanceFactor(*node);
  if (factor > 1)
  {
    // LR сначала превращается в LL поворотом левого ребёнка.
    if (balanceFactor(*node->left) < 0)
    {
      rotateLeft(node->left);
    }
    rotateRight(node);
  }
  else if (factor < -1)
  {
    // RL сначала превращается в RR поворотом правого ребёнка.
    if (balanceFactor(*node->right) > 0)
    {
      rotateRight(node->right);
    }
    rotateLeft(node);
  }
}

// Рекурсивно находит место ключа и при успешной вставке балансирует предков на обратном пути.
// Суть: добавить новый ключ, сохранив порядок BST и баланс AVL, дубликат не добавлять.
bool SearchTree::insertAVL(Link& node, int key)
{
  if (!node)
  {
    node = std::make_unique<Node>(key);
    return true;
  }
  if (key == node->key)
  {
    return false;
  }
  Link& child = key < node->key ? node->left : node->right;
  const bool inserted = insertAVL(child, key);
  if (inserted)
  {
    // При возврате из рекурсии дети уже сбалансированы, исправляем их родителя.
    balance(node);
  }
  return inserted;
}

// Выбирает рекурсивную вставку с балансировкой для AVL или итеративную вставку без поворотов для BST.
// Суть: добавить ключ по правилам выбранного вида дерева и сообщить, был ли он новым.
bool SearchTree::insert(int key)
{
  if (kind == Kind::AVL)
  {
    return insertAVL(root, key);
  }
  // У обычного BST нет поворотов. Цикл безопасен и для цепочки из 10000 узлов.
  Link* link = &root;
  while (*link)
  {
    if (key == (*link)->key)
    {
      return false;
    }
    link = key < (*link)->key ? &(*link)->left : &(*link)->right;
  }
  *link = std::make_unique<Node>(key);
  return true;
}

// Спускается от корня по сравнениям ключей, не меняет дерево и не передаёт владение узлами.
// Суть: проверить наличие ключа, на каждом шаге исключая одно из поддеревьев.
bool SearchTree::search(int key) const
{
  const Node* node = root.get();
  while (node)
  {
    if (key == node->key)
    {
      return true;
    }
    // Общий поиск одинаков для BST и AVL, отличается только длина пути.
    node = key < node->key ? node->left.get() : node->right.get();
  }
  return false;
}

// Для AVL читает сохранённую высоту, для BST обходит узлы явным стеком пар «узел, глубина».
// Суть: определить число уровней дерева, включая глубокую BST-цепочку без рекурсивного обхода.
int SearchTree::height() const
{
  if (kind == Kind::AVL)
  {
    return cachedHeight(root);
  }
  // BST не обновляет кеш. Измеряем его форму отдельно от замеров времени.
  int result = 0;
  std::vector<std::pair<const Node*, int>> pending;
  if (root)
  {
    pending.emplace_back(root.get(), 1);
  }
  while (!pending.empty())
  {
    const auto [node, depth] = pending.back();
    pending.pop_back();
    result = std::max(result, depth);
    if (node->left)
    {
      pending.emplace_back(node->left.get(), depth + 1);
    }
    if (node->right)
    {
      pending.emplace_back(node->right.get(), depth + 1);
    }
  }
  return result;
}

// Печатает правую ветвь, текущий узел и левую ветвь, для AVL дополнительно показывает высоту и баланс.
// Суть: наглядно отобразить структуру поддерева и его показатели балансировки.
void SearchTree::print(const Node* node, std::ostream& out, int depth, char side, bool showBalance)
{
  if (!node)
  {
    return;
  }
  // Правое поддерево выше корня, левое ниже. Отступ отражает глубину.
  print(node->right.get(), out, depth + 1, 'R', showBalance);
  out << std::string(depth * 4, ' ') << side << ": " << node->key;
  if (showBalance)
  {
    out << " (h=" << node->height << ", bf=" << balanceFactor(*node) << ')';
  }
  out << '\n';
  print(node->left.get(), out, depth + 1, 'L', showBalance);
}

// Запускает вывод от корня с нулевой глубиной либо печатает сообщение о пустом дереве.
// Суть: показать всё дерево через общий интерфейс BST и AVL.
void SearchTree::print(std::ostream& out) const
{
  if (!root)
  {
    out << "(пусто)\n";
  }
  else
  {
    print(root.get(), out, 0, '*', kind == Kind::AVL);
  }
}

// Поворотами убирает левых детей корня, затем по одному отделяет и уничтожает узлы без рекурсивной цепочки.
// Суть: освободить все узлы дерева с ограниченной глубиной стека даже у вырожденного BST.
SearchTree::~SearchTree()
{
  // Рекурсивное разрушение глубокой BST-цепочки заменяем циклом без выделений.
  while (root)
  {
    if (root->left)
    {
      // Правый поворот постепенно освобождает левую сторону корня.
      rotateRight(root);
    }
    else
    {
      auto removed = std::move(root);
      root = std::move(removed->right);
      // У removed больше нет детей, его уничтожение не запускает длинную рекурсию.
    }
  }
}
