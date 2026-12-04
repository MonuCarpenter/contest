def solve(): 
    n = int(input())

    max_value = 0
    for i in range(3): 
        digit = int(input())
        max_value = max(max_value,n - digit)
    print(max_value) 


def main():
    test_cases = int(input())
    for i in range(test_cases):
        solve()

if __name__ == "__main__": main() 
