#include "Graph.h"

#include <algorithm>
#include <ostream>
#include <queue>
#include <stdexcept>
#include <utility>

// Проверяет число вершин и создаёт для каждой пустой список исходящих соседей.
// Подготавливает ориентированный граф без рёбер с вершинами 0..V-1.
Graph::Graph(int vertices)
{
  if (vertices < 0)
  {
    throw std::invalid_argument("Количество вершин не может быть отрицательным");
  }
  adjacency.resize(static_cast<std::size_t>(vertices));
}

// Сравнивает индекс с границами графа и при нарушении бросает out_of_range.
// Защищает операции графа от неверного номера вершины.
void Graph::checkVertex(int vertex) const
{
  if (vertex < 0 || vertex >= vertexCount())
  {
    throw std::out_of_range("Номер вершины должен быть в диапазоне 0..V-1");
  }
}

// Суммирует длины всех списков исходящих соседей, каждое направленное ребро учитывает один раз.
// Возвращает текущее количество рёбер графа.
std::size_t Graph::edgeCount() const
{
  std::size_t count = 0;
  for (const auto& neighbors : adjacency)
  {
    count += neighbors.size();
  }
  return count;
}

// Проверяет оба конца, ищет повтор в списке from и добавляет to только при его отсутствии.
// Создаёт направленное ребро и сообщает, изменился ли граф.
bool Graph::addEdge(int from, int to)
{
  checkVertex(from);
  checkVertex(to);
  auto& neighbors = adjacency[from];
  if (std::find(neighbors.begin(), neighbors.end(), to) != neighbors.end())
  {
    return false;
  }
  // Сохраняем только from -> to. Обратное ребро само не появляется.
  neighbors.push_back(to);
  return true;
}

// Находит to среди соседей from и удаляет найденную запись, отсутствие ребра возвращает false.
// Убирает заданное направленное ребро, сохраняя остальные связи.
bool Graph::removeEdge(int from, int to)
{
  checkVertex(from);
  checkVertex(to);
  auto& neighbors = adjacency[from];
  const auto position = std::find(neighbors.begin(), neighbors.end(), to);
  if (position == neighbors.end())
  {
    return false;
  }
  neighbors.erase(position); // Порядок остальных соседей сохраняется.
  return true;
}

// Перебирает вершины и печатает их списки исходящих соседей после размеров графа.
// Показывает структуру графа в виде списков смежности.
void Graph::print(std::ostream& out) const
{
  out << "V=" << vertexCount() << ", E=" << edgeCount() << '\n';
  for (int vertex = 0; vertex < vertexCount(); ++vertex)
  {
    out << vertex << ':';
    for (int neighbor : adjacency[vertex])
    {
      out << ' ' << neighbor;
    }
    out << '\n';
  }
}

// Помечает вершину до спуска и рекурсивно посещает только ещё не обработанных соседей.
// Дописывает достижимую часть графа в общий результат обхода в глубину.
void Graph::visit(const Adjacency& graph, int vertex, std::vector<bool>& visited, std::vector<int>& order)
{
  // Отметка до спуска предотвращает повторный вход через цикл или петлю.
  visited[vertex] = true;
  order.push_back(vertex);
  for (int neighbor : graph[vertex])
  {
    if (!visited[neighbor])
    {
      visit(graph, neighbor, visited, order);
    }
  }
}

// Создаёт отдельные отметки посещения и запускает рекурсивный обход от проверенной стартовой вершины.
// Возвращает порядок DFS по направленным рёбрам из start.
std::vector<int> Graph::dfs(int start) const
{
  checkVertex(start);
  std::vector<bool> visited(vertexCount(), false);
  std::vector<int> order;
  visit(adjacency, start, visited, order);
  return order;
}

// Хранит в явном стеке вершину и следующего соседа, воспроизводя последовательность рекурсивных вызовов.
// Выполняет тот же DFS без использования рекурсивного стека вызовов.
std::vector<int> Graph::dfsIterative(int start) const
{
  checkVertex(start);
  std::vector<bool> visited(vertexCount(), false);
  std::vector<int> order{start};
  // Кадр хранит вершину и индекс следующего соседа, как при остановке рекурсивного вызова.
  std::vector<std::pair<int, std::size_t>> stack{{start, 0}};
  visited[start] = true;
  while (!stack.empty())
  {
    auto& [vertex, next] = stack.back();
    if (next == adjacency[vertex].size())
    {
      stack.pop_back();
      continue;
    }
    const int neighbor = adjacency[vertex][next++];
    if (!visited[neighbor])
    {
      visited[neighbor] = true;
      order.push_back(neighbor);
      stack.emplace_back(neighbor, 0);
      // После emplace_back ссылки на старый кадр больше не используем: vector мог переразместиться.
    }
  }
  return order;
}

// Обрабатывает вершины очередью и запоминает предшественника при первом обнаружении каждого соседа.
// Получает порядок BFS и данные для восстановления кратчайших путей.
Graph::BfsResult Graph::runBfs(int start) const
{
  checkVertex(start);
  BfsResult result{{}, std::vector<int>(vertexCount(), -1)};
  std::queue<int> queue;
  // previous одновременно хранит предшественника и признак обнаружения вершины.
  result.previous[start] = start;
  queue.push(start);
  while (!queue.empty())
  {
    const int vertex = queue.front();
    queue.pop();
    result.order.push_back(vertex);
    for (int neighbor : adjacency[vertex])
    {
      if (result.previous[neighbor] == -1)
      {
        result.previous[neighbor] = vertex; // Помечаем при добавлении, а не при извлечении.
        queue.push(neighbor);
      }
    }
  }
  return result;
}

// Запускает общий BFS и извлекает из его результата только последовательность посещения.
// Возвращает обход в ширину из заданной вершины.
std::vector<int> Graph::bfs(int start) const
{
  return runBfs(start).order;
}

// Добавляет обратные связи во временную проекцию и запускает DFS из каждой непосещённой вершины.
// Разбивает вершины на компоненты связности без учёта направления рёбер.
std::vector<std::vector<int>> Graph::weakComponents() const
{
  // Для слабой связности строим временную неориентированную проекцию.
  // Исходные направления остаются неизменными для обходов и кратчайшего пути.
  Adjacency weak = adjacency;
  for (int vertex = 0; vertex < vertexCount(); ++vertex)
  {
    for (int neighbor : adjacency[vertex])
    {
      if (vertex != neighbor)
      {
        weak[neighbor].push_back(vertex);
      }
    }
  }
  std::vector<bool> visited(vertexCount(), false);
  std::vector<std::vector<int>> components;
  for (int vertex = 0; vertex < vertexCount(); ++vertex)
  {
    if (!visited[vertex])
    {
      components.emplace_back();
      visit(weak, vertex, visited, components.back());
    }
  }
  return components;
}

// Выполняет BFS, затем идёт по предшественникам от цели к старту и разворачивает найденную цепочку.
// Возвращает путь с минимальным числом рёбер или пустой результат, если цель недостижима.
std::vector<int> Graph::shortestPath(int start, int end) const
{
  checkVertex(end);
  const auto result = runBfs(start);
  if (result.previous[end] == -1)
  {
    return {};
  }
  // Восстанавливаем цепочку предшественников от цели до начала, затем разворачиваем.
  std::vector<int> path;
  for (int vertex = end; vertex != start; vertex = result.previous[vertex])
  {
    path.push_back(vertex);
  }
  path.push_back(start);
  std::reverse(path.begin(), path.end());
  return path;
}
