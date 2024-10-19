import os
import codecs

home = os.environ['HOME']
try:
    current_repos = codecs.open(f'{home}/.repos', 'r').readlines()
except FileNotFoundError:
    current_repos = []

def main():
    workspaces = ['principia', 'duoc', 'sarcophagus']
    file = codecs.open(f'{home}/.repos', 'a')
    for workspace in workspaces:
        repos = get_repos(workspace)
        write_repos(workspace, repos, file)
    file.close()

def get_repos(workspace):
    repos = []
    dirs = os.listdir(f'{home}/{workspace}')
    for dir in dirs:
        if check_git(workspace, dir):
            repos.append(dir)
    return repos

def check_git(workspace, dir):
    try:
        childs = os.listdir(f'{home}/{workspace}/{dir}')
    except FileNotFoundError:
        return False
    if '.git' in childs:
        return True

def write_repos(workspace, repos, file):
    for repo in repos:
        repo_dir = f'{home}/{workspace}/{repo}\n'
        if repo_dir not in current_repos:
            file.write(repo_dir)
            print(f'added {repo}')

if __name__ == '__main__':
    main()
