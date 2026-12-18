# Installation and Run Guide (Fedora i686)

1. Open Fedora Terminal.
2. Install the build tools:
   ```bash
   sudo dnf install gcc make git -y
   ```
3. Clone the public GitHub repository:
   ```bash
   git clone https://github.com/codewithtafseer/SmartProcessManager.git
   cd SmartProcessManager
   ```
4. Compile the source on the 32-bit Fedora machine:
   ```bash
   make
   ```
5. Run the application:
   ```bash
   ./spm
   ```

The project is source code, not a Windows executable. Building on i686 Fedora creates a native 32-bit Linux program. Normal monitoring does not require root privileges.
