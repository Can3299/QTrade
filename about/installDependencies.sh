if command -v apt >/dev/null; then
    echo "Package manager: apt (Debian/Ubuntu)"
    echo "Download process is starting"
    sleep 3

    apt install build-essential -y
    apt install cmake -y
    apt install openssl -y
    apt install libssl-dev -y
    apt install libcurl-dev -y
    apt install libboost-all-dev -y


elif command -v dnf >/dev/null; then
    echo "Package manager: dnf (Fedora/RHEL)"
    echo "Download process is starting"
    sleep 3

    dnf install cmake -y
    dnf install openssl-devel -y
    dnf isntall libcurl-devel -y
    dnf install boost-devel -y


elif command -v yum >/dev/null; then
    echo "Package manager: yum (RHEL/CentOS)"


elif command -v pacman >/dev/null; then
    echo "Package manager: pacman (Arch)"
    echo "Download process is starting"
    sleep 3

    pacman -S base-devel --noconfirm
    pacman -S cmake --noconfirm
    pacman -S openssl --noconfirm
    pacman -S curl --noconfirm
    pacman -S boost --noconfirm


elif command -v zypper >/dev/null; then
    echo "Package manager: zypper (openSUSE)"


elif command -v apk >/dev/null; then
    echo "Package manager: apk (Alpine)"


else
    echo "An unknown or proprietary package manager is using."
fi
