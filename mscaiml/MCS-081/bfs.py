def bfs(adj: list) -> list: 
    queue = []
    visited = [] 

    queue.append(0)
    visited[0] = 1

    result = []
    while len(queue) > 0: 
        front = queue[0]
        queue = queue[1:]
        
        result.append(front)
        for ele in adj[front]: 
            if visited[ele] == 0: 
                queue.append(ele)
                visited[ele] = 1 
    
    return result 


def main(): 
    adj = [[1,2,5], [0,3,4], [0], [1], [1, 5], [0,4]] 
    
    result = bfs(adj)
    print(result)

if __name__ == "__main__": main() 
