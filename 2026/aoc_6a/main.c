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
    graph->current_node_count += 1;
}
int64_t GetEdgeCount(Graph* graph, int64_t node_id) {
    for (size_t i = 0; i < graph->total_nodes; i++) {
        if (graph->node[i].id == node_id) {
            return graph->node[i].edge_count;
        }
    }
}
int64_t GetIndex(Graph* graph, int64_t node_id) {
    for (size_t i = 0; i < graph->total_nodes; i++) {
        if (graph->node[i].id == node_id) {
            return i;
        }
    }
    return -1;
}
void SetCoordinates(Graph* graph, int64_t node_id, int64_t x, int64_t y) {
    graph->node[node_id].x = x;
    graph->node[node_id].y = y;
    graph->node[node_id].has_coordinates = true;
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
    Graph network;
    GraphNew(&network, node_count);

    const uint16_t buffer_length = 50;
    char buffer[buffer_length];
    while (fgets(buffer, buffer_length, file)) {
        buffer[strcspn(buffer, "\n")] = 0;
        int64_t function_return = ParseInputAndAddNode(&network, buffer);
        if (function_return == -1) {
            return -1;
        }
    }
    fclose(file);

    Graph connected_network;
    SetUpGraphForAllConnectedNodes(&connected_network, &network);
    if (connected_network.node[0].vertices[0] == -1) {
        return -1;
    }

    AssignCoordinates(&connected_network);

    int64_t middle_id = FindCentralNode(&connected_network);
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

int64_t CountConnectedVertices(Graph* network, int64_t index) {
    int64_t count = 0;
    for (size_t i = 0; i < network->node[index].edge_count; i++) {
        if (GetIndex(network, network->node[index].vertices[i]) > -1) {
            count++;
        }
    }
    return count;
}

bool NodePresentInVertices(int64_t* vertices, int64_t vertex_count, int64_t node_id) {
    for (int64_t i = 0; i < vertex_count; i++) {
        if (vertices[i] == node_id) {
            return true;
        }
    }
    return false;
}

int64_t CountOtherConnections(Graph* network, int64_t index, int64_t* vertices, int64_t vertex_count) {
    int64_t count = 0;
    for (size_t i = 0; i < network->total_nodes; i++) {
        if (i != index) {
            for (size_t j = 0; j < network->node[i].edge_count; j++) {
                if ((network->node[i].vertices[j] == network->node[index].id) && !NodePresentInVertices(vertices, vertex_count, network->node[i].vertices[j])) {
                    count++;
                }
            }
        }
    }
    return count;
}

void CombineArrays(int64_t* total_vertices, int64_t total_vertex_count, int64_t* direct_vertices, int64_t direct_vertex_count, int64_t* other_vertices, int64_t other_vertex_count) {
    int64_t index = 0;
    for (int64_t i = 0; i < direct_vertex_count; i++) {
        total_vertices[i] = direct_vertices[i];
        index++;
    }
    for (int64_t j = 0; j < other_vertex_count; j++) {
        total_vertices[direct_vertex_count + j] = other_vertices[j];
        index++;
    }

    if (index != total_vertex_count) {
        printf("The expected size of the final array doesn't match the assigned size\n");
        total_vertices[0] = -1;
    }
}

void ParseAndAddConnectedNodes(Graph* connected_network, Graph* network, int64_t index) {
    int64_t node_id = network->node[index].id;

    // first identify connected nodes from directly connected list
    int64_t connected_vertex_count = CountConnectedVertices(network, index);
    int64_t* vertices = calloc(connected_vertex_count, sizeof(Node));
    int64_t connected_edge_count = 0;
    for (size_t j = 0; j < network->node[index].edge_count; j++) {
        if (GetIndex(network, network->node[index].vertices[j]) > -1) {
            vertices[connected_edge_count++] = network->node[index].vertices[j];
        }
    }

    // next identify nodes that connected only to the node and not from it
    int64_t other_connected_count = CountOtherConnections(network, index, vertices, connected_edge_count);
    int64_t* other_vertices = calloc(other_connected_count, sizeof(Node));
    int64_t other_edge_count = 0;
    for (size_t k = 0; k < network->total_nodes; k++) {
        if (k != index) {
            for (size_t m = 0; m < network->node[k].edge_count; m++) {
                if ((network->node[k].vertices[m] == network->node[index].id) && !NodePresentInVertices(vertices, connected_edge_count, network->node[k].id)) {
                    other_vertices[other_edge_count++] = network->node[k].id;
                }
            }
        }
    }

    // now combine both parts together
    int64_t total_vertex_count = connected_edge_count + other_edge_count;
    int64_t* total_vertices = calloc(total_vertex_count, sizeof(Node));
    CombineArrays(total_vertices, total_vertex_count, vertices, connected_edge_count, other_vertices, other_edge_count);

    NodeNew(connected_network, node_id, total_vertex_count, total_vertices);
}

void SetUpGraphForAllConnectedNodes(Graph* connected_network, Graph* network) {
    GraphNew(connected_network, network->total_nodes);

    for (size_t i = 0; i < network->total_nodes; i++) {
        ParseAndAddConnectedNodes(connected_network, network, i);
        if (connected_network->node[i].vertices[0] == -1) {
            connected_network->node[0].vertices[0] = -1;
        }
    }
}

void GetMaxEdges(Graph* network, int64_t** max_edges) {
    for (size_t i = 0; i < network->total_nodes; i++) {
        (*max_edges)[i] = network->node[i].edge_count;
    }
}

bool NodeAlreadyAssigned(Graph* network, int64_t index) {
    return (network->node[index].has_coordinates);
}

bool NodesHaveSharedConnection(Graph* network, int64_t index_1, int64_t index_2) {
    for (size_t i = 0; i < network->node[index_1].edge_count; i++) {
        for (size_t j = 0; j < network->node[index_2].edge_count; j++) {
            if ((network->node[index_1].vertices[i] == network->node[index_2].vertices[j]) && !NodeAlreadyAssigned(network, GetIndex(network, network->node[index_1].vertices[i]))) {
                return true;
            }
        }
    }
    return false;
}

void AssignStartingCoordinates(Graph* network, int64_t** max_edges, size_t** assigned_nodes, size_t* assigned_index, int64_t main_node_index, int64_t adjacent_node_1, int64_t adjacent_node_2) {
    int64_t adjacent_index_1 = GetIndex(network, network->node[main_node_index].vertices[adjacent_node_1]);
    int64_t adjacent_index_2 = GetIndex(network, network->node[main_node_index].vertices[adjacent_node_2]);
    SetCoordinates(network, adjacent_index_1, g_NEIGHBOURS[0][0], g_NEIGHBOURS[0][1]);
    (*assigned_nodes)[(*assigned_index)++] = adjacent_index_1;
    SetCoordinates(network, adjacent_index_2, g_NEIGHBOURS[1][0], g_NEIGHBOURS[1][1]);
    (*assigned_nodes)[(*assigned_index)++] = adjacent_index_2;

    (*max_edges)[main_node_index] -= 2;
    (*max_edges)[adjacent_index_1]--;
    (*max_edges)[adjacent_index_2]--;
}

void FindAStartingNode(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t** max_edges) {
    for (size_t i = 0; i < network->total_nodes; i++) {
        if (network->node[i].edge_count == g_MAX_CONNECTIONS_PER_NODE) {
            SetCoordinates(network, i, 0, 0);
            (*assigned_nodes)[(*assigned_index)++] = i;
            // need to find two adjacent nodes (on a diagonal) and put them
            // close to each other, i.e. they can't be on opposite sides
            for (size_t j = 0; j < network->node[i].edge_count - 1; j++) {
                for (size_t k = j + 1; k < network->node[i].edge_count; k++) {
                    if (NodesHaveSharedConnection(network, GetIndex(network, network->node[i].vertices[j]), GetIndex(network, network->node[i].vertices[k]))) {
                        AssignStartingCoordinates(network, max_edges, assigned_nodes, assigned_index, i, j, k);
                    }
                    if (*assigned_index > 1) {
                        break;
                    }
                }
                if (*assigned_index > 1) {
                    break;
                }
            }
            // the remaining two nodes must fit in the remaining slots
            size_t current_index = 2;
            for (size_t m = 0; m < network->node[i].edge_count; m++) {
                if (!NodeAlreadyAssigned(network, GetIndex(network, network->node[i].vertices[m]))) {
                    int64_t remaining_index = GetIndex(network, network->node[i].vertices[m]);
                    SetCoordinates(network, remaining_index, g_NEIGHBOURS[current_index][0], g_NEIGHBOURS[current_index][1]);
                    (*assigned_nodes)[(*assigned_index)++] = remaining_index;

                    (*max_edges)[i]--;
                    (*max_edges)[remaining_index]--;
                    current_index++;
                    if (current_index == g_MAX_CONNECTIONS_PER_NODE) {
                        break;
                    }
                }
            }
            return;
        }
    }

    printf("Failed to find a node with 4 connections\n");
}

bool IsNodeAtCoordinate(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t x, int64_t y) {
    for (size_t i = 0; i < *assigned_index; i++) {
        if ((network->node[(*assigned_nodes)[i]].x == x) && (network->node[(*assigned_nodes)[i]].y == y)) {
            return true;
        }
    }
    return false;
}

int64_t GetValidAdjacentNode(Graph* network, int64_t base_index, int64_t other_index) {
    int64_t adjacent_node = g_ERROR;
    for (size_t i = 0; i < network->node[base_index].edge_count; i++) {
        for (size_t j = 0; j < network->node[other_index].edge_count; j++) {
            if ((network->node[base_index].vertices[i] == network->node[other_index].vertices[j]) && !NodeAlreadyAssigned(network, GetIndex(network, network->node[base_index].vertices[i]))) {
                if (adjacent_node != g_ERROR) {
                    return g_ERROR;
                } else {
                    adjacent_node = GetIndex(network, network->node[base_index].vertices[i]);
                }
            }
        }
    }
    return adjacent_node;
}

int64_t GetIndexFromCoordinates(Graph* network, int64_t x, int64_t y) {
    for (size_t i = 0; i < network->total_nodes; i++) {
        if ((network->node[i].has_coordinates) && (network->node[i].x == x) && (network->node[i].y == y)) {
            return i;
        }
    }
    return g_ERROR;
}
void CheckDiagonalAndAddCoordinates(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t** max_edges, int64_t base_index, size_t diagonal) {
    int64_t diag_x = network->node[base_index].x + g_DIAGONALS[diagonal][0];
    int64_t diag_y = network->node[base_index].y + g_DIAGONALS[diagonal][1];
    if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, diag_x, diag_y)) {
        return;
    }
    int64_t other_index = GetIndexFromCoordinates(network, diag_x, diag_y);
    if (other_index == -1) {
        return;
    }

    // if we have a diagonal, we want only one of the nodes adjacent to both
    // to have no coordinates, or we don't know which one to choose
    if (IsNodeAtCoordinate(network, assigned_nodes, assigned_index, network->node[base_index].x, diag_y) != IsNodeAtCoordinate(network, assigned_nodes, assigned_index, diag_x, network->node[base_index].y)) {
        int64_t adjacent_index = GetValidAdjacentNode(network, base_index, other_index);
        if (adjacent_index == g_ERROR) {
            return;
        }
        if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, diag_x, network->node[base_index].y)) {
            SetCoordinates(network, adjacent_index, diag_x, network->node[base_index].y);
        } else {
            SetCoordinates(network, adjacent_index, network->node[base_index].x, diag_y);
        }
        (*assigned_nodes)[(*assigned_index)++] = adjacent_index;
        (*max_edges)[base_index]--;
        (*max_edges)[other_index]--;
        (*max_edges)[adjacent_index] -= 2;
    }
}

void CheckBetweenAndAddCoordinates(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t** max_edges, int64_t base_index, size_t direction) {
    int64_t neigh_x = network->node[base_index].x + 2 * g_NEIGHBOURS[direction][0];
    int64_t neigh_y = network->node[base_index].y + 2 * g_NEIGHBOURS[direction][1];
    if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, neigh_x, neigh_y)) {
        return;
    }
    int64_t other_index = GetIndexFromCoordinates(network, neigh_x, neigh_y);
    if (other_index == -1) {
        return;
    }

    int64_t between_x = neigh_x;
    int64_t between_y = neigh_y;
    if (neigh_x == network->node[base_index].x) {
        between_y = (network->node[base_index].y + neigh_y) / 2;
    } else {
        between_x = (network->node[base_index].x + neigh_x) / 2;
    }

    if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, between_x, between_y)) {
        int64_t between_index = GetValidAdjacentNode(network, base_index, other_index);
        if (between_index == g_ERROR) {
            return;
        }
        SetCoordinates(network, between_index, between_x, between_y);
        (*assigned_nodes)[(*assigned_index)++] = between_index;
        (*max_edges)[base_index]--;
        (*max_edges)[other_index]--;
        (*max_edges)[between_index] -= 2;
    }
}

void AddIfAdjacent(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t** max_edges, int64_t base_index, int64_t other_index, int64_t candidate_x, int64_t candidate_y) {
    int64_t candidate_index = g_ERROR;
    for (size_t i = 0; i < network->node[base_index].edge_count; i++) {
        int64_t adjacent_main_index = GetIndex(network, network->node[base_index].vertices[i]);
        if ((adjacent_main_index == other_index) || (IsNodeAtCoordinate(network, assigned_nodes, assigned_index, network->node[adjacent_main_index].x, network->node[adjacent_main_index].y))) {
            continue;
        }
        for (size_t j = 0; j < network->node[other_index].edge_count; j++) {
            int64_t adjacent_other_index = GetIndex(network, network->node[other_index].vertices[j]);
            if (adjacent_other_index == base_index) {
                continue;
            }
            size_t next_node_edge_count = network->node[adjacent_other_index].edge_count;
            for (size_t k = 0; k < next_node_edge_count; k++) {
                int64_t two_over_index = GetIndex(network, network->node[adjacent_other_index].vertices[k]);
                if ((two_over_index == base_index) || IsNodeAtCoordinate(network, assigned_nodes, assigned_index, network->node[two_over_index].x, network->node[two_over_index].y)) {
                    continue;
                }
                if (adjacent_main_index == two_over_index) {
                    if (candidate_index == g_ERROR) {
                        candidate_index = adjacent_main_index;
                    } else {
                        return;
                    }
                }
            }
        }
    }

    if (candidate_index == g_ERROR) {
        return;
    }
    SetCoordinates(network, candidate_index, candidate_x, candidate_y);
    (*assigned_nodes)[(*assigned_index)++] = candidate_index;
    (*max_edges)[base_index]--;
    (*max_edges)[candidate_index]--;
}

void CheckAdjacentAndAddCoordinates(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t** max_edges, int64_t base_index, size_t direction) {
    int64_t neigh_x = network->node[base_index].x + g_NEIGHBOURS[direction][0];
    int64_t neigh_y = network->node[base_index].y + g_NEIGHBOURS[direction][1];
    if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, neigh_x, neigh_y)) {
        return;
    }
    int64_t other_index = GetIndexFromCoordinates(network, neigh_x, neigh_y);
    if (other_index == -1) {
        return;
    }

    // check each direction around the main node for a node without coordinates
    for (size_t i = 0; i < g_MAX_CONNECTIONS_PER_NODE; i++) {
        if (i == direction) {
            continue;
        }

        int64_t candidate_x = network->node[base_index].x + g_NEIGHBOURS[i][0];
        int64_t candidate_y = network->node[base_index].y + g_NEIGHBOURS[i][1];
        if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, candidate_x, candidate_y)) {
            AddIfAdjacent(network, assigned_nodes, assigned_index, max_edges, base_index, other_index, candidate_x, candidate_y);
        }
    }
}

void CheckSpareAndAddCoordinates(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t** max_edges, int64_t base_index) {
    if ((network->node[base_index].edge_count != 4) || ((*max_edges)[base_index] != 1)) {
        return;
    }

    int64_t new_x = g_ERROR;
    int64_t new_y = g_ERROR;
    for (size_t i = 0; i < g_MAX_CONNECTIONS_PER_NODE; i++) {
        new_x = network->node[base_index].x + g_NEIGHBOURS[i][0];
        new_y = network->node[base_index].y + g_NEIGHBOURS[i][1];
        if (!IsNodeAtCoordinate(network, assigned_nodes, assigned_index, new_x, new_y)) {
            break;
        }
    }
    if (new_x == g_ERROR) {
        return;
    }

    for (size_t i = 0; i < network->node[base_index].edge_count; i++) {
        int64_t candidate_index = GetIndex(network, network->node[base_index].vertices[i]);
        if (!NodeAlreadyAssigned(network, candidate_index)) {
            SetCoordinates(network, candidate_index, new_x, new_y);
            (*assigned_nodes)[(*assigned_index)++] = candidate_index;
            (*max_edges)[base_index]--;
            (*max_edges)[candidate_index]--;

            return;
        }
    }
}

void FindAndConnectAdjacentNodes(Graph* network, size_t** assigned_nodes, size_t* assigned_index, int64_t** max_edges) {
    for (size_t i = 0; i < *assigned_index; i++) {
        if ((*max_edges)[(*assigned_nodes)[i]] > 0) {
            for (size_t j = 0; j < g_MAX_CONNECTIONS_PER_NODE; j++) {
                // check diagonals
                // looking for a diagonal with coordinates and
                // an adjacent node 'between' without coordinates
                CheckDiagonalAndAddCoordinates(network, assigned_nodes, assigned_index, max_edges, (*assigned_nodes)[i], j);

                // check the node between this node and one 2 spaces away
                CheckBetweenAndAddCoordinates(network, assigned_nodes, assigned_index, max_edges, (*assigned_nodes)[i], j);

                CheckAdjacentAndAddCoordinates(network, assigned_nodes, assigned_index, max_edges, (*assigned_nodes)[i], j);

                CheckSpareAndAddCoordinates(network, assigned_nodes, assigned_index, max_edges, (*assigned_nodes)[i]);
            }
        }
    }
}

void AssignCoordinates(Graph* network) {
    // start by creating array for the size of each node
    int64_t* max_edges = calloc(network->total_nodes, sizeof(int64_t));
    GetMaxEdges(network, &max_edges);

    // find a point with 4 edges and treat this as the origin
    size_t* assigned_nodes = calloc(network->total_nodes, sizeof(int64_t));
    size_t assigned_index = 0;
    FindAStartingNode(network, &assigned_nodes, &assigned_index, &max_edges);

    size_t previous_assigned = 1;
    while (assigned_index != previous_assigned) {
        previous_assigned = assigned_index;
        FindAndConnectAdjacentNodes(network, &assigned_nodes, &assigned_index, &max_edges);
    }
    if (assigned_index < (network->total_nodes / 2)) {
        printf("ERROR: Found a small network. Solution might not be right\n");
    }
}

void VisualiseNetwork(Graph* network, int64_t min_x, int64_t max_x, int64_t min_y, int64_t max_y) {
    for (int64_t x = min_x; x <= max_x; x++) {
        for (int64_t y = min_y; y <= max_y; y++) {
            bool is_present = false;
            for (size_t i = 0; i < network->total_nodes; i++) {
                if ((network->node[i].x == x) && (network->node[i].y == y)) {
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

    int64_t mid_x = (max_x + min_x) / 2;
    int64_t mid_y = (max_y + min_y) / 2;
    int64_t central_node_index = GetIndexFromCoordinates(network, mid_x, mid_y);

    // VisualiseNetwork(network, min_x, max_x, min_y, max_y);

    return network->node[central_node_index].id;
}
