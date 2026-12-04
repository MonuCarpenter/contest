def dfs(visited, adj, result, src):
    result.append(src)

    for ele in adj[src]: 
        if visited[ele] == 0:            
            visited[ele] = 1
            dfs(visited, adj, result, ele)



def main(): 
    adj = [[1,2,5], [0,3,4], [0], [1], [1, 5], [0,4]] 

    visited = [0] * len(adj)
    result = [] 
    src = 0
    visited[src] = 1; 

    dfs(visited, adj, result, src)

    print(result)


if __name__ == "__main__": main()
