#include "Trie.h"

#include <stdexcept>

// Просматривает все символы до изменения дерева и отвергает значения вне диапазона a-z.
// Суть: допустить только строки, символы которых можно безопасно превратить в индексы детей.
void Trie::validate(std::string_view text)
{
  // Проверяем всю строку до вставки, чтобы неверный символ не оставил часть пути.
  for (char ch : text)
  {
    if (ch < 'a' || ch > 'z')
    {
      throw std::invalid_argument("Trie поддерживает только буквы a-z");
    }
  }
}

// Проходит по буквам слова, создаёт недостающие узлы и устанавливает конечный маркер.
// Суть: добавить слово с переиспользованием общих префиксов и отличить новую запись от дубликата.
bool Trie::insert(std::string_view word)
{
  validate(word);
  Node* node = &root;
  for (char ch : word)
  {
    auto& child = node->children[ch - 'a'];
    if (!child)
    {
      child = std::make_unique<Node>();
    }
    node = child.get();
  }
  // Путь может быть общим с длинным словом, отдельный маркер отличает целое слово.
  const bool inserted = !node->terminal;
  node->terminal = true;
  return inserted;
}

// Следует по символам строки и возвращает невладеющий адрес узла либо nullptr при отсутствующем переходе.
// Суть: найти конец пути заданного префикса независимо от наличия там целого слова.
const Trie::Node* Trie::findNode(std::string_view text) const
{
  validate(text);
  const Node* node = &root;
  for (char ch : text)
  {
    node = node->children[ch - 'a'].get();
    if (!node)
    {
      return nullptr;
    }
  }
  return node;
}

// Находит узел пути и дополнительно проверяет, отмечен ли он как конец слова.
// Суть: отличить сохранённое слово от префикса более длинной записи.
bool Trie::search(std::string_view word) const
{
  const Node* node = findNode(word);
  return node && node->terminal;
}

// Проверяет существование пути префикса, не требуя конечного маркера слова.
// Суть: определить, представлен ли заданный префикс путём в Trie, включая пустой префикс.
bool Trie::startsWith(std::string_view prefix) const
{
  // Пустой префикс ведёт в корень даже у пустого Trie.
  return findNode(prefix) != nullptr;
}

// Обходит детей от a до z, сохраняет слова у конечных маркеров и откатывает общий строковый буфер.
// Суть: собрать все слова поддерева в лексикографическом порядке без отдельной сортировки.
void Trie::collect(const Node& node, std::string& word, std::vector<std::string>& result)
{
  if (node.terminal)
  {
    result.push_back(word);
  }
  // Переходы a-z дают лексикографический порядок без дополнительной сортировки.
  for (std::size_t i = 0; i < node.children.size(); ++i)
  {
    if (node.children[i])
    {
      word.push_back(static_cast<char>('a' + i));
      collect(*node.children[i], word, result);
      word.pop_back(); // Возвращаем общий буфер к префиксу родителя перед соседней ветвью.
    }
  }
}

// Создаёт результат и временный буфер префикса, затем запускает сбор слов от корня.
// Суть: вернуть отдельный упорядоченный список всех хранимых слов.
std::vector<std::string> Trie::getAllWords() const
{
  std::vector<std::string> result;
  std::string word;
  collect(root, word, result);
  return result;
}
