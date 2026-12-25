#include <stdio.h>
#include <time.h>
#include <inttypes.h>
#include <string.h>
#include <stdbool.h>
#include "../../shared/c_utils.h"

/*
I want to create a (directed) graph. Interesting to see what that's like in C
without visualising the graph, I'm not fully sure how to find the 'middle'
I'm wondering if it could be the node whose vertices have the most edges?

confused how to approach this, sort of creating a visual graph
is that simple? I feel like visualising a graph is complex
will think if there's some criteria I can apply to find the 'middle'

if an element isn't a listed node, assume that it's a 'spoke' off the network
I think I can ignore those and focus on any node connecting to at least two
others, where connecting to exactly two suggests a corner
first thing is to create a different version of the graph only counting edges
to nodes that exist in the graph, i.e. not including the 'spokes'
then see if the corners are obvious
if they are, then can look at what element is furthest from each corner
that would be the one in the 'middle' of the graph

have set up graphs as uni-directional. But I think treating as bi-directional
works better for the puzzle. Then can see what is connected the most

what about assigning coordinates to each node and building a structure for
the network that way?
I think I can use two things to make this approach work
if two known coordinates are on a diagonal and they connect to a node between
them that doesn't have coordinates, those can be connected
.....
.uk..
.kk..
.....

the other situation is similarly where two coordinates are known, but then we
know that another node is equidistant from both known nodes
then, what nodes are known, we can infer the coordinates of the unknown node
..3..
..2..
.k1k.
..2..
..3..
any node that is directly connected to two known nodes, must be between them
we may be able to get nodes further away, if other nodes are known

making progress, but I've made this so complicated by having at least 3
different IDs for the nodes. Partly this is warranted. But I need to call them
in a clear and consistent way to avoid some issues that I think I'm having

the above two situations aren't enough to solve the problem
they only fill in gaps between nodes. But I need to extend outwards
another situation I can use is where an unknown node is directly next to one node
and two away from another, where the two known nodes are adjacent and
the further node is connected via either of the known nodes
.....
...x.
..kk.
..kk.
.....

another situation is where we have a known coordinate surrounded by known
coordinates. If there is a spare node, we know what coordinates to use
.....
..x..
.kok.
..k..
.....

got the solution, but made a mistake in thinking this was uni-directional
want to change that to have a better solution, which I can use in the next part

mostly got this done, but have managed to end up with a rectangle, not the
expected square. Need to figure out why some columns/rows aren't picked up

I think what's missing is that I've captured the situations to expand outwards
but I'm not doing the simple thing of making sure nodes next to each other are
connected. That may solve the issue I'm getting
getting frustrated by trying to debug this messy script
think it's best to re-write functions to be simpler and cleaner
and then have a much clearer logic that is easier to sort through

MAKE graph
FIND node in the 'middle' of the graph
RETURN node id
*/

typedef struct {
    int64_t id;
    size_t edge_count;
    int64_t* vertices;
    bool has_coordinates;
    int64_t x;
    int64_t y;
    size_t connections;
} Node;
typedef struct {
    size_t total_nodes;
    size_t current_node_count;
    Node* node;
} Graph;

// values set according to quadrants of a unit circle
const int64_t g_DIAGONALS[4][2] = {
    {1, 1},
    {-1, 1},
    {-1, -1},
    {1, -1}
};
const int64_t g_NEIGHBOURS[4][2] = {
    {1, 0},
    {0, 1},
    {-1, 0},
    {0, -1}
};
const int64_t g_ERROR = -999999;
const int64_t g_MAX_CONNECTIONS_PER_NODE = 4;

void GraphNew(Graph* graph, size_t total_nodes) {
    graph->total_nodes = total_nodes;
    graph->current_node_count = 0;
    graph->node = calloc(total_nodes, sizeof(Node));
}
void NodeNew(Graph* graph, int64_t node_id, int64_t edge_count, int64_t* vertices) {
    graph->node[graph->current_node_count].id = node_id;
    graph->node[graph->current_node_count].edge_count = edge_count;
    graph->node[graph->current_node_count].vertices = vertices;
    graph->node[graph->current_node_count].has_coordinates = false;
    graph->node[graph->current_node_count].x = 0;
    graph->node[graph->current_node_count].y = 0;
    graph->node[graph->current_node_count].connections = 0;
    graph->current_node_count += 1;
}

void FreeNodeVertices(Graph* graph) {
    for (size_t i = 0; i < graph->total_nodes; i++) {
        free(graph->node[i].vertices);
        graph->node[i].vertices = NULL;
    }
}
void FreeGraph(Graph* graph, bool are_vertices_alloc) {
    if (are_vertices_alloc) {
        FreeNodeVertices(graph);
    }
    free(graph->node);
    graph->node = NULL;
    free(graph);
    graph = NULL;
}

int64_t GetIndex(Graph* graph, int64_t node_id) {
    for (size_t i = 0; i < graph->total_nodes; i++) {
        if (graph->node[i].id == node_id) {
            return i;
        }
    }
    return g_ERROR;
}
void AddVertex(Graph* graph, int64_t node_id, int64_t vertex_id) {
    int64_t node_index = GetIndex(graph, node_id);
    if (node_index != g_ERROR) {
        graph->node[node_index].vertices[(graph->node[node_index].edge_count)++] = vertex_id;
    } else {
        int64_t* vertices_array = calloc(g_MAX_CONNECTIONS_PER_NODE, sizeof(int64_t));
        vertices_array[0] = vertex_id;
        NodeNew(graph, node_id, 1, vertices_array);
    }
}
void AddVertexPair(Graph* graph, int64_t node_id, int64_t vertex_id) {
    AddVertex(graph, node_id, vertex_id);
    AddVertex(graph, vertex_id, node_id);
}
void SetCoordinates(Graph* graph, int64_t node_index, int64_t x, int64_t y) {
    graph->node[node_index].x = x;
    graph->node[node_index].y = y;
    graph->node[node_index].has_coordinates = true;
}

void SetUpGraphForAllConnectedNodes(Graph* connected_graph, Graph* graph);
int64_t ParseInputAndAddNode(Graph* network, char* buffer);
void AssignCoordinates(Graph* network);
int64_t FindCentralNode(Graph* network);

int main(int argc, char* argv[])
{
    struct timeval start, end;
    mingw_gettimeofday(&start, NULL);

    // read puzzle input
    FILE* file;
    // file = fopen("test_input.txt", "r");
    file = fopen("input.txt", "r");
    if (!file) {
        printf("Error opening file\n");
        return -1;
    }

    size_t node_count = CountLines(file);
    Graph* network = malloc(sizeof(Graph));
    GraphNew(network, node_count);

    const uint16_t buffer_length = 50;
    char buffer[buffer_length];
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        int64_t function_return = ParseInputAndAddNode(network, buffer);
        if (function_return == -1) {
            return -1;
        }
    }
    fclose(file);

    Graph* connected_network = malloc(sizeof(Graph));
    SetUpGraphForAllConnectedNodes(connected_network, network);
    FreeGraph(network, false);

    AssignCoordinates(connected_network);

    int64_t middle_id = FindCentralNode(connected_network);
    FreeGraph(connected_network, true);
    if (middle_id == g_ERROR) {
        return -1;
    }
    printf("The ID of the middle node is: %" PRIi64 "\n", middle_id);

    mingw_gettimeofday(&end, NULL);
    uint64_t elapsed = ((end.tv_sec - start.tv_sec) * 1000000) + (end.tv_usec - start.tv_usec);
    printf("%" PRIu64 " microsec\n", elapsed);
}

int64_t CountVertices(const char* buffer) {
    const char* buffer_copy = buffer;
    int64_t count = 1;
    while (buffer_copy = strchr(buffer_copy, ',')) {
        count++;
        buffer_copy++;
    }
    return count;
}

int64_t ParseInputAndAddNode(Graph* network, char* buffer) {
    int64_t vertex_count = CountVertices(buffer);
    int64_t* vertices = calloc(vertex_count, sizeof(int64_t));

    char* endptr;
    char* id_str = strtok(buffer, "-,");
    int64_t node_id = strtoll(id_str, &endptr, 10);
    char* vertex = strtok(NULL, "-,");
    int64_t edge_count = 0;
    while (vertex) {
        endptr = NULL;
        int64_t new_vertex = strtoll(vertex, &endptr, 10);
        if (new_vertex == utils_ERROR) {
            return -1;
        }
        vertices[edge_count++] = new_vertex;
        vertex = strtok(NULL, "-,");
    }
    NodeNew(network, node_id, edge_count, vertices);
    return 0;
}

void BuildFullNetwork(Graph* connected_network, Graph* network, size_t index) {
    int64_t node_id = network->node[index].id;
    for (size_t i = 0; i < network->node[index].edge_count; i++) {
        AddVertexPair(connected_network, node_id, network->node[index].vertices[i]);
    }
}

bool NodeAlreadyCounted(int64_t** unique_nodes, size_t* unique_count, int64_t node_id) {
    for (size_t i = 0; i < (*unique_count); i++) {
        if ((*unique_nodes)[i] == node_id) {
            return true;
        }
    }
    return false;
}

void CheckAndAddNode(int64_t** unique_nodes, size_t* count, int64_t node_id) {
    if (!NodeAlreadyCounted(unique_nodes, count, node_id)) {
        (*unique_nodes)[(*count)++] = node_id;
    }
}

size_t CountUniqueNodes(Graph* network) {
    size_t count = 0;
    int64_t* unique_nodes = calloc(network->total_nodes * g_MAX_CONNECTIONS_PER_NODE, sizeof(int64_t));
    for (size_t i = 0; i < network->total_nodes; i++) {
        CheckAndAddNode(&unique_nodes, &count, network->node[i].id);
        for (size_t j = 0; j < network->node[i].edge_count; j++) {
            CheckAndAddNode(&unique_nodes, &count, network->node[i].vertices[j]);
        }
    }
    free(unique_nodes);
    unique_nodes = NULL;
    return count;
}

void SetUpGraphForAllConnectedNodes(Graph* connected_network, Graph* network) {
    size_t unique_nodes = CountUniqueNodes(network);
    GraphNew(connected_network, unique_nodes);

    size_t network_index = 0;
    while (connected_network->current_node_count < unique_nodes) {
        BuildFullNetwork(connected_network, network, network_index);
        network_index++;
    }
}

bool NodeHasCoordinates(Graph* network, int64_t node_index) {
    return (network->node[node_index].has_coordinates);
}

bool NodeIdHasCoordinates(Graph* network, int64_t node_id) {
    int64_t node_index = GetIndex(network, node_id);
    return NodeHasCoordinates(network, node_index);
}

void MakeConnection(Graph* network, int64_t node_1_index, int64_t node_2_index) {
    (network->node[node_1_index].connections)++;
    (network->node[node_2_index].connections)++;
}

void AddCoordinates(Graph* network, int64_t node_index, int64_t node_x, int64_t node_y, size_t** assigned_nodes, size_t* assigned_index, int64_t joined_node_index) {
    SetCoordinates(network, node_index, node_x, node_y);
    (*assigned_nodes)[(*assigned_index)++] = node_index;
    MakeConnection(network, node_index, joined_node_index);
}

bool IsNodeAtCoordinate(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t x, int64_t y) {
    for (size_t i = 0; i < *assigned_index; i++) {
        if ((network->node[(*assigned_nodes)[i]].x == x) && (network->node[(*assigned_nodes)[i]].y == y)) {
            return true;
        }
    }
    return false;
}

int64_t GetIndexFromCoordinates(Graph* network, int64_t x, int64_t y) {
    for (size_t i = 0; i < network->total_nodes; i++) {
        if ((network->node[i].has_coordinates) && (network->node[i].x == x) && (network->node[i].y == y)) {
            return i;
        }
    }
    return g_ERROR;
}

bool MatchingId(int64_t node_id_1, int64_t node_id_2) {
    return (node_id_1 == node_id_2);
}

size_t NumberOfConnections(Graph* network, int64_t index_1, int64_t index_2) {
    size_t connections = 0;
    for (size_t i = 0; i < network->node[index_1].edge_count; i++) {
        for (size_t j = 0; j < network->node[index_2].edge_count; j++) {
            if (MatchingId(network->node[index_1].vertices[i], network->node[index_2].vertices[j])) {
                connections++;
            }
        }
    }
    return connections;
}

size_t NumberOfConnectionsWithCoordinates(Graph* network, int64_t index_1, int64_t index_2) {
    size_t connections = 0;
    for (size_t i = 0; i < network->node[index_1].edge_count; i++) {
        for (size_t j = 0; j < network->node[index_2].edge_count; j++) {
            if (MatchingId(network->node[index_1].vertices[i], network->node[index_2].vertices[j]) && NodeIdHasCoordinates(network, network->node[index_1].vertices[i])) {
                connections++;
            }
        }
    }
    return connections;
}

bool IsSamePosition(int64_t base_node_x, int64_t base_node_y, int64_t diag_index_x, int64_t diag_index_y, size_t neighbour_direction, size_t diagonal_direction) {
    return ((base_node_x + g_NEIGHBOURS[neighbour_direction][0]) == (diag_index_x + g_DIAGONALS[diagonal_direction][0])) && ((base_node_y + g_NEIGHBOURS[neighbour_direction][1]) == (diag_index_y + g_DIAGONALS[diagonal_direction][1]));
}

void FindRightCoordinates(Graph* network, int64_t node_index, size_t** assigned_nodes, size_t* assigned_index, int64_t joined_node_index, int64_t adjacent_node_index) {
    if (adjacent_node_index == g_ERROR) {
        for (size_t d = 0; d < g_MAX_CONNECTIONS_PER_NODE; d++) {
            if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, g_NEIGHBOURS[d][0], g_NEIGHBOURS[d][1])) {
                AddCoordinates(network, node_index, g_NEIGHBOURS[d][0], g_NEIGHBOURS[d][1], assigned_nodes, assigned_index, joined_node_index);
                return;
            }
        }
    }

    for (size_t i = 0; i < g_MAX_CONNECTIONS_PER_NODE; i++) {
        for (size_t j = 0; j < g_MAX_CONNECTIONS_PER_NODE; j++) {
            if (IsSamePosition(network->node[joined_node_index].x, network->node[joined_node_index].y, network->node[adjacent_node_index].x, network->node[adjacent_node_index].y, i, j) && !IsNodeAtCoordinate(network, assigned_nodes, assigned_index, g_NEIGHBOURS[i][0], g_NEIGHBOURS[i][1])) {
                AddCoordinates(network, node_index, g_NEIGHBOURS[i][0], g_NEIGHBOURS[i][1], assigned_nodes, assigned_index, joined_node_index);
                return;
            }
        }
    }
}

void FindAdjacentNodesAndAssign(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t node_index, int64_t joining_node_id) {
    for (size_t i = 0; i < network->node[node_index].edge_count; i++) {
        if ((NumberOfConnections(network, GetIndex(network, joining_node_id), GetIndex(network, network->node[node_index].vertices[i])) == 2) && !NodeHasCoordinates(network, GetIndex(network, network->node[node_index].vertices[i]))) {
            if (!NodeHasCoordinates(network, GetIndex(network, joining_node_id))) {
                FindRightCoordinates(network, GetIndex(network, joining_node_id), assigned_nodes, assigned_index, node_index, g_ERROR);
            }
            FindRightCoordinates(network, GetIndex(network, network->node[node_index].vertices[i]), assigned_nodes, assigned_index, node_index, GetIndex(network, joining_node_id));
            return;
        }
    }
}

void SearchSurroundingNodes(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t node_index) {
    FindAdjacentNodesAndAssign(network, assigned_nodes, assigned_index, node_index, network->node[node_index].vertices[0]);
    // repeat to get the node on the other side
    FindAdjacentNodesAndAssign(network, assigned_nodes, assigned_index, node_index, network->node[node_index].vertices[0]);
    // get the remaining node
    for (size_t i = 0; i < network->node[node_index].edge_count; i++) {
        if (!NodeIdHasCoordinates(network, network->node[node_index].vertices[i])) {
            FindRightCoordinates(network, GetIndex(network, network->node[node_index].vertices[i]), assigned_nodes, assigned_index, node_index, g_ERROR);
            return;
        }
    }
}

void FindAStartingNode(Graph* network, size_t** assigned_nodes, size_t* assigned_index) {
    for (size_t i = 0; i < network->total_nodes; i++) {
        if (network->node[i].edge_count == g_MAX_CONNECTIONS_PER_NODE) {
            SetCoordinates(network, i, 0, 0);
            (*assigned_nodes)[(*assigned_index)++] = i;
            SearchSurroundingNodes(network, assigned_nodes, assigned_index, i);
            return;
        }
    }
    printf("Failed to find a node with 4 connections\n");
}

int64_t GetDiagonalIndex(Graph* network, int64_t base_index, size_t direction) {
    int64_t diag_x = network->node[base_index].x + g_DIAGONALS[direction][0];
    int64_t diag_y = network->node[base_index].y + g_DIAGONALS[direction][1];
    int64_t diag_node_index = GetIndexFromCoordinates(network, diag_x, diag_y);
    if (diag_node_index == g_ERROR) {
        return g_ERROR;
    }
    size_t connections = NumberOfConnections(network, base_index, diag_node_index);
    size_t connections_with_coordinates = NumberOfConnectionsWithCoordinates(network, base_index, diag_node_index);
    return ((connections == 2) && (connections_with_coordinates == 1)) ? diag_node_index : g_ERROR;
}

int64_t GetOnlySharedIndexWithoutCoordinates(Graph* network, int64_t base_index, int64_t other_index) {
    for (size_t i = 0; i < network->node[base_index].edge_count; i++) {
        for (size_t j = 0; j < network->node[other_index].edge_count; j++) {
            if ((network->node[base_index].vertices[i] == network->node[other_index].vertices[j]) && !NodeHasCoordinates(network, GetIndex(network, network->node[base_index].vertices[i]))) {
                return GetIndex(network, network->node[base_index].vertices[i]);
            }
        }
    }
    printf("ERROR: reached a point that should be impossible in GetOnlySharedIndexWithoutCoordinates()\n");
    return g_ERROR;
}

void AddDiagonalCoordinates(Graph* network, int64_t base_index, int64_t diag_index, size_t** assigned_nodes, size_t* assigned_index) {
    int64_t adjacent_index = GetOnlySharedIndexWithoutCoordinates(network, base_index, diag_index);
    if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, network->node[base_index].x, network->node[diag_index].y)) {
        AddCoordinates(network, adjacent_index, network->node[base_index].x, network->node[diag_index].y, assigned_nodes, assigned_index, base_index);
    } else {
        AddCoordinates(network, adjacent_index, network->node[diag_index].x, network->node[base_index].y, assigned_nodes, assigned_index, base_index);
    }
    MakeConnection(network, adjacent_index, diag_index);
}

void HandleDiagonals(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t base_index) {
    if (network->node[base_index].connections == network->node[base_index].edge_count) {
        return;
    }

    for (size_t d = 0; d < g_MAX_CONNECTIONS_PER_NODE; d++) {
        int64_t diag_index = GetDiagonalIndex(network, base_index, d);
        if ((diag_index != g_ERROR) && NodeHasCoordinates(network, diag_index)) {
            AddDiagonalCoordinates(network, base_index, diag_index, assigned_nodes, assigned_index);
        }
    }
}

// later logic handles if there's more than one shared index at this distance
int64_t GetSharedIndexAtOneTwoDistance(Graph* network, int64_t base_index, int64_t adjacent_index) {
    int64_t shared_index = g_ERROR;
    for (size_t i = 0; i < network->node[base_index].edge_count; i++) {
        for (size_t j = 0; j < network->node[adjacent_index].edge_count; j++) {
            int64_t one_removed_index = GetIndex(network, network->node[adjacent_index].vertices[j]);
            for (size_t k = 0; k < network->node[one_removed_index].edge_count; k++) {
                if ((network->node[base_index].vertices[i] == network->node[one_removed_index].vertices[k]) && !NodeHasCoordinates(network, GetIndex(network, network->node[base_index].vertices[i]))) {
                    return GetIndex(network, network->node[base_index].vertices[i]);
                }
            }
        }
    }
    return shared_index;
}

void GetAdjacentAndSharedIndex(Graph* network, int64_t base_index, size_t direction, int64_t* adjacent_index, int64_t* shared_node_index) {
    int64_t adj_x = network->node[base_index].x + g_NEIGHBOURS[direction][0];
    int64_t adj_y = network->node[base_index].y + g_NEIGHBOURS[direction][1];
    int64_t adj_node_index = GetIndexFromCoordinates(network, adj_x, adj_y);
    if (adj_node_index == g_ERROR) {
        return;
    }

    int64_t shared_index = GetSharedIndexAtOneTwoDistance(network, base_index, adj_node_index);
    if (shared_index == g_ERROR) {
        return;
    }

    *adjacent_index = adj_node_index;
    *shared_node_index = shared_index;
}

void AddAdjacentCoordinates(Graph* network, int64_t base_index, int64_t adjacent_index, int64_t shared_index, size_t** assigned_nodes, size_t* assigned_index) {
    int64_t base_x = network->node[base_index].x;
    int64_t base_y = network->node[base_index].y;
    int64_t adj_x = network->node[adjacent_index].x;
    int64_t adj_y = network->node[adjacent_index].y;
    int64_t shared_x = base_x;
    int64_t shared_y = base_y;

    if (IsNodeAtCoordinate(network, assigned_nodes, assigned_index, base_x, adj_y) == IsNodeAtCoordinate(network, assigned_nodes, assigned_index, adj_x, base_y)) {
        return;
    }

    if (base_x == adj_x) {
        if (IsNodeAtCoordinate(network, assigned_nodes, assigned_index, base_x - 1, base_y)) {
            shared_x += 1;
        } else {
            shared_x -= 1;
        }
    } else {
        if (IsNodeAtCoordinate(network, assigned_nodes, assigned_index, base_x, base_y - 1)) {
            shared_y += 1;
        } else {
            shared_y -= 1;
        }
    }
    AddCoordinates(network, shared_index, shared_x, shared_y, assigned_nodes, assigned_index, base_index);
}

void HandleAdjacent(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t base_index) {
    if (network->node[base_index].connections == network->node[base_index].edge_count) {
        return;
    }

    for (size_t d = 0; d < g_MAX_CONNECTIONS_PER_NODE; d++) {
        int64_t adjacent_index = g_ERROR;
        int64_t shared_node_index = g_ERROR;
        GetAdjacentAndSharedIndex(network, base_index, d, &adjacent_index, &shared_node_index);
        if ((adjacent_index != g_ERROR) && (shared_node_index != g_ERROR)) {
            AddAdjacentCoordinates(network, base_index, adjacent_index, shared_node_index, assigned_nodes, assigned_index);
        }
    }
}

void GetSpareXAndY(Graph* network, int64_t* new_x, int64_t* new_y, int64_t base_index, size_t** assigned_nodes, size_t* assigned_index) {
    for (size_t i = 0; i < g_MAX_CONNECTIONS_PER_NODE; i++) {
        *new_x = network->node[base_index].x + g_NEIGHBOURS[i][0];
        *new_y = network->node[base_index].y + g_NEIGHBOURS[i][1];
        if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, *new_x, *new_y)) {
            return;
        }
    }
}

void AddSpareCoordinate(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t base_index) {
    if ((network->node[base_index].edge_count != 4) || (network->node[base_index].connections != 3)) {
        return;
    }

    int64_t new_x = g_ERROR;
    int64_t new_y = g_ERROR;
    GetSpareXAndY(network, &new_x, &new_y, base_index, assigned_nodes, assigned_index);
    if (new_x == g_ERROR) {
        return;
    }

    for (size_t i = 0; i < network->node[base_index].edge_count; i++) {
        int64_t candidate_index = GetIndex(network, network->node[base_index].vertices[i]);
        if (!NodeHasCoordinates(network, candidate_index)) {
            AddCoordinates(network, candidate_index, new_x, new_y, assigned_nodes, assigned_index, base_index);
            return;
        }
    }
}

void FindAndConnectAdjacentNodes(Graph* network, size_t** assigned_nodes, size_t* assigned_index) {
    for (size_t i = 0; i < *assigned_index; i++) {
        if (network->node[(*assigned_nodes)[i]].connections < network->node[(*assigned_nodes)[i]].edge_count) {
            HandleDiagonals(network, assigned_nodes, assigned_index, (*assigned_nodes)[i]);

            HandleAdjacent(network, assigned_nodes, assigned_index, (*assigned_nodes)[i]);

            AddSpareCoordinate(network, assigned_nodes, assigned_index, (*assigned_nodes)[i]);
        }
    }
}

void AssignCoordinates(Graph* network) {
    size_t* assigned_nodes = calloc(network->total_nodes, sizeof(int64_t));
    size_t assigned_index = 0;
    FindAStartingNode(network, &assigned_nodes, &assigned_index);

    while (assigned_index < network->total_nodes) {
        FindAndConnectAdjacentNodes(network, &assigned_nodes, &assigned_index);
    }

    free(assigned_nodes);
    assigned_nodes = NULL;
}

void VisualiseNetwork(Graph* network, int64_t min_x, int64_t max_x, int64_t min_y, int64_t max_y) {
    for (int64_t x = min_x; x <= max_x; x++) {
        for (int64_t y = min_y; y <= max_y; y++) {
            bool is_present = false;
            for (size_t i = 0; i < network->total_nodes; i++) {
                if ((network->node[i].x == x) && (network->node[i].y == y) && (network->node[i].has_coordinates == true)) {
                    is_present = true;
                    break;
                }
            }
            printf("%c", (is_present) ? '+' : ' ');
        }
        printf("\n");
    }
}

int64_t FindCentralNode(Graph* network) {
    int64_t min_x = 0;
    int64_t max_x = 0;
    int64_t min_y = 0;
    int64_t max_y = 0;
    for (size_t i = 0; i < network->total_nodes; i++) {
        min_x = (network->node[i].x < min_x) ? network->node[i].x : min_x;
        max_x = (network->node[i].x > max_x) ? network->node[i].x : max_x;
        min_y = (network->node[i].y < min_y) ? network->node[i].y : min_y;
        max_y = (network->node[i].y > max_y) ? network->node[i].y : max_y;
    }

    if ((max_x - min_x) != (max_y - min_y)) {
        printf("ERROR: The final solution isn't a square, when it's supposed to be one\n");
        return g_ERROR;
    }

    int64_t mid_x = (max_x + min_x) / 2;
    int64_t mid_y = (max_y + min_y) / 2;
    int64_t central_node_index = GetIndexFromCoordinates(network, mid_x, mid_y);

    // VisualiseNetwork(network, min_x, max_x, min_y, max_y);

    return (network->node[central_node_index].id);
}
