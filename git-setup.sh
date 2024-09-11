!#/bin/bash

read -p 'Enter your github username: ' name
read -p 'Enter your email: ' email
if [ ! -d "$HOME/.ssh" ]; then
    mkdir "$HOME/.ssh"
fi
echo "Setting up git config"
git config --global user.name "$name"
git config --global user.email "$email"
ssh-keygen -t ed25519 -C "$email" -f "$HOME/.ssh/github"
echo 'SSH key generated successfully'
echo eval "$(ssh-agent -s)"
echo eval "$(ssh-agent)" # just in case the first one doesn't work
ssh-add "$HOME/.ssh/github"
echo 'SSH key added successfully'
cat "$HOME/.ssh/github.pub"
