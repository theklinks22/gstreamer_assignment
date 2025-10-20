# Gstreamer Project Deployment

This directory contains deployment scripts and systemd user service files for the CameraService and EndpointService.

## Files

- `deploy.sh` - Main deployment script
- `cameraservice.service` - Systemd user service template for CameraService
- `endpointservice.service` - Systemd user service template for EndpointService

## Prerequisites

Build the project first using CMake from the project root:

```bash
mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
cd ..
```

## Quick Start

### Install and Setup User Services

```bash
# Make script executable
chmod +x deployment/deploy.sh

# Install binaries to /opt/gstreamer_project (requires sudo for system directory)
sudo ./deployment/deploy.sh install

# Setup systemd user services for current user (no sudo needed)
./deployment/deploy.sh service

# Start the services for current user (no sudo needed)
./deployment/deploy.sh start

# Check status
./deployment/deploy.sh status
```

### Custom User or Installation Location

```bash
# Install to a custom location
sudo ./deployment/deploy.sh -p /usr/local/gstreamer_project install

# Setup services for a specific user
./deployment/deploy.sh -u alice service

# Start services for a specific user
./deployment/deploy.sh -u alice start
```

## Commands

- `install` - Install binaries to the specified location (requires sudo for system directories)
- `service` - Setup systemd user services (no sudo needed)
- `start` - Start services for the specified user (no sudo needed)
- `stop` - Stop services for the specified user (no sudo needed)
- `restart` - Restart services for the specified user (no sudo needed)
- `status` - Show service status for the specified user (no sudo needed)
- `uninstall` - Remove user services and installation

## Options

- `-p, --prefix PATH` - Set installation prefix (default: `/opt/gstreamer_project`)
- `-u, --user USER` - Set user for services (default: current user)
- `-h, --help` - Show help

## Key Benefits of User Services

- **Display Access**: Services run as regular user with proper access to X11/Wayland display
- **No Root Required**: After installation, all service management runs as regular user
- **User Permissions**: Services have same permissions as the user (access to user files, etc.)
- **Automatic Startup**: Services can be configured to start when user logs in

## Service Details

### CameraService

- **Port**: 8080 (REST API)
- **Description**: Video streaming and camera management service
- **Dependencies**: Network

### EndpointService

- **Socket**: `/tmp/endpointservice.sock`
- **Description**: Video stream endpoint management service
- **Dependencies**: Network, CameraService

The EndpointService depends on CameraService and will automatically start after it.

## Manual Service Management

You can also manage the services directly with systemctl:

```bash
# Start services (as current user)
systemctl --user start cameraservice
systemctl --user start endpointservice

# Stop services (as current user)
systemctl --user stop endpointservice
systemctl --user stop cameraservice

# Check status (as current user)
systemctl --user status cameraservice
systemctl --user status endpointservice

# View logs (as current user)
journalctl --user -u cameraservice -f
journalctl --user -u endpointservice -f
```

## Logs

Service logs are available via systemd journal:

```bash
# Follow logs for both services (as current user)
journalctl --user -u cameraservice -u endpointservice -f

# View recent logs (as current user)
journalctl --user -u cameraservice --since "1 hour ago"
journalctl --user -u endpointservice --since "1 hour ago"
```

## Uninstalling

To completely remove the installation:

```bash
sudo ./deployment/deploy.sh uninstall
```

This will:

- Stop and disable the services
- Remove the systemd service files
- Remove the installation directory
- Clean up systemd configuration
