#include <bits/stdc++.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

using namespace std;

vector<string> split(const string &s, char delim) {
    vector<string> res;
    string cur;
    for (char c : s) {
        if (c == delim) {
            if (!cur.empty()) res.push_back(cur);
            cur.clear();
        } else cur += c;
    }
    if (!cur.empty()) res.push_back(cur);
    return res;
}

vector<char*> build_args(vector<string> &cmd) {
    vector<char*> args;
    for (string &s : cmd)
        args.push_back(const_cast<char*>(s.c_str()));
    args.push_back(nullptr);
    return args;
}

void execute_command(string input) {
    vector<string> pipe_cmds = split(input, '|');
    int n = pipe_cmds.size();
    int prev_fd = -1;

    for (int i = 0; i < n; i++) {
        int fd[2];
        if (i < n - 1) pipe(fd);

        pid_t pid = fork();
        if (pid == 0) {
            if (prev_fd != -1) {
                dup2(prev_fd, STDIN_FILENO);
                close(prev_fd);
            }

            if (i < n - 1) {
                dup2(fd[1], STDOUT_FILENO);
                close(fd[0]);
                close(fd[1]);
            }

            vector<string> tokens = split(pipe_cmds[i], ' ');
            vector<string> cmd;
            int in_fd = -1, out_fd = -1;

            for (int j = 0; j < tokens.size(); j++) {
                if (tokens[j] == "<") {
                    in_fd = open(tokens[j + 1].c_str(), O_RDONLY);
                    dup2(in_fd, STDIN_FILENO);
                    close(in_fd);
                    j++;
                } else if (tokens[j] == ">") {
                    out_fd = open(tokens[j + 1].c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    dup2(out_fd, STDOUT_FILENO);
                    close(out_fd);
                    j++;
                } else {
                    cmd.push_back(tokens[j]);
                }
            }

            vector<char*> args = build_args(cmd);
            execvp(args[0], args.data());
            exit(1);
        }

        if (prev_fd != -1) close(prev_fd);
        if (i < n - 1) {
            close(fd[1]);
            prev_fd = fd[0];
        }
        waitpid(pid, nullptr, 0);
    }
}

int main() {
    while (true) {
        cout << "myshell$ ";
        string input;
        getline(cin, input);

        if (input == "exit") break;

        if (input.substr(0, 2) == "cd") {
            string path = input.substr(3);
            chdir(path.c_str());
            continue;
        }

        execute_command(input);
    }
    return 0;
}
