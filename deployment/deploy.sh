#!/bin/bash

# Gstreamer Project Deployment Script
# Simple deployment for CameraService and EndpointService

set -e  # Exit on any error

# Configuration
INSTALL_PREFIX="/opt/gstreamer_project"
BUILD_DIR="build"
SERVICES=("cameraservice" "endpointservice")

# Detect the original user (handle sudo case)
if [[ -n "${SUDO_USER:-}" ]]; then
    SERVICE_USER="$SUDO_USER"
else
    SERVICE_USER="$(whoami)"
fi

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Logging functions
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Function to print usage
usage() {
    cat << EOF
Usage: $0 [OPTIONS] COMMAND

Commands:
    install     Install binaries to specified location
    service     Setup systemd user services
    start       Start the services for current user
    stop        Stop the services for current user
    restart     Restart the services for current user
    status      Check service status for current user
    uninstall   Remove installation and services
    help        Show this help message

Options:
    -h, --help              Show this help message
    -p, --prefix PATH       Set installation prefix (default: /opt/gstreamer_project)
    -u, --user USER         Set user for services (default: current user)

Examples:
    $0 install                          # Install binaries to /opt/gstreamer_project (requires sudo)
    $0 service                          # Setup user services for current user
    $0 start                            # Start services for current user
    $0 -u alice service                 # Setup services for user 'alice'

Note: install requires sudo, but service/start/stop/restart run as regular user

EOF
}

# Check if running as root for system operations
check_root_for_install() {
    if [[ $EUID -ne 0 ]]; then
        log_error "Installing to system directories requires root privileges"
        log_info "Try: sudo $0 $*"
        exit 1
    fi
}

# Install binaries
install_binaries() {
    log_info "Installing binaries to $INSTALL_PREFIX..."
    
    # Create directories
    mkdir -p "$INSTALL_PREFIX/bin"
    
    # Install binaries
    if [[ -f "$BUILD_DIR/CameraService/CameraService" ]]; then
        cp "$BUILD_DIR/CameraService/CameraService" "$INSTALL_PREFIX/bin/"
        chmod +x "$INSTALL_PREFIX/bin/CameraService"
        log_success "Installed CameraService"
    else
        log_error "CameraService binary not found. Build the project first."
        exit 1
    fi
    
    if [[ -f "$BUILD_DIR/EndpointService/EndpointService" ]]; then
        cp "$BUILD_DIR/EndpointService/EndpointService" "$INSTALL_PREFIX/bin/"
        chmod +x "$INSTALL_PREFIX/bin/EndpointService"
        log_success "Installed EndpointService"
    else
        log_error "EndpointService binary not found. Build the project first."
        exit 1
    fi
    
    log_success "Installation completed"
}

# Setup systemd services
setup_services() {
    log_info "Setting up systemd user services for user '$SERVICE_USER'..."
    
    local script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
    local user_service_dir
    
    # Get the user's systemd directory
    if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
        # Current user
        user_service_dir="$HOME/.config/systemd/user"
        mkdir -p "$user_service_dir"
    else
        # Different user - need to get their home directory
        local user_home
        user_home=$(getent passwd "$SERVICE_USER" | cut -d: -f6)
        if [[ -z "$user_home" ]]; then
            log_error "User '$SERVICE_USER' not found"
            exit 1
        fi
        user_service_dir="$user_home/.config/systemd/user"
        sudo -u "$SERVICE_USER" mkdir -p "$user_service_dir"
    fi
    
    # Copy and configure service files
    for service in "${SERVICES[@]}"; do
        local service_file="$script_dir/${service}.service"
        if [[ -f "$service_file" ]]; then
            # Replace placeholders
            local target_file="$user_service_dir/${service}.service"
            sed "s|INSTALL_PREFIX|$INSTALL_PREFIX|g" "$service_file" > "$target_file"
            
            # Set ownership if installing for different user
            if [[ "$SERVICE_USER" != "$(whoami)" ]]; then
                chown "$SERVICE_USER:$SERVICE_USER" "$target_file"
            fi
            
            log_success "Installed ${service}.service for user $SERVICE_USER"
        else
            log_error "Service file $service_file not found"
            exit 1
        fi
    done
    
    # Reload user systemd daemon
    if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
        systemctl --user daemon-reload
        # Enable services
        for service in "${SERVICES[@]}"; do
            systemctl --user enable "${service}.service"
            log_success "Enabled ${service}.service for user $SERVICE_USER"
        done
    else
        sudo -u "$SERVICE_USER" systemctl --user daemon-reload
        # Enable services
        for service in "${SERVICES[@]}"; do
            sudo -u "$SERVICE_USER" systemctl --user enable "${service}.service"
            log_success "Enabled ${service}.service for user $SERVICE_USER"
        done
    fi
    
    log_success "Systemd user services setup completed"
}

# Start services
start_services() {
    log_info "Starting services for user '$SERVICE_USER'..."
    
    for service in "${SERVICES[@]}"; do
        if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
            systemctl --user start "${service}.service"
        else
            sudo -u "$SERVICE_USER" systemctl --user start "${service}.service"
        fi
        log_success "Started ${service}.service"
    done
}

# Stop services
stop_services() {
    log_info "Stopping services for user '$SERVICE_USER'..."
    
    for service in "${SERVICES[@]}"; do
        if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
            systemctl --user stop "${service}.service" || true
        else
            sudo -u "$SERVICE_USER" systemctl --user stop "${service}.service" || true
        fi
        log_success "Stopped ${service}.service"
    done
}

# Restart services
restart_services() {
    log_info "Restarting services for user '$SERVICE_USER'..."
    
    for service in "${SERVICES[@]}"; do
        if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
            systemctl --user restart "${service}.service"
        else
            sudo -u "$SERVICE_USER" systemctl --user restart "${service}.service"
        fi
        log_success "Restarted ${service}.service"
    done
}

# Check service status
check_status() {
    log_info "Service status for user '$SERVICE_USER':"
    
    for service in "${SERVICES[@]}"; do
        echo -e "\n${BLUE}=== ${service}.service ===${NC}"
        if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
            systemctl --user status "${service}.service" --no-pager || true
        else
            sudo -u "$SERVICE_USER" systemctl --user status "${service}.service" --no-pager || true
        fi
    done
}

# Uninstall everything
uninstall() {
    log_warning "This will remove all Gstreamer Project services and installations!"
    read -p "Are you sure? (y/N): " -n 1 -r
    echo
    if [[ ! $REPLY =~ ^[Yy]$ ]]; then
        log_info "Uninstall cancelled"
        exit 0
    fi
    
    # Stop and disable user services
    for service in "${SERVICES[@]}"; do
        if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
            systemctl --user stop "${service}.service" 2>/dev/null || true
            systemctl --user disable "${service}.service" 2>/dev/null || true
        else
            sudo -u "$SERVICE_USER" systemctl --user stop "${service}.service" 2>/dev/null || true
            sudo -u "$SERVICE_USER" systemctl --user disable "${service}.service" 2>/dev/null || true
        fi
        log_success "Stopped and disabled ${service}.service"
    done
    
    # Remove user service files
    local user_service_dir
    if [[ "$SERVICE_USER" == "$(whoami)" ]]; then
        user_service_dir="$HOME/.config/systemd/user"
    else
        local user_home
        user_home=$(getent passwd "$SERVICE_USER" | cut -d: -f6)
        user_service_dir="$user_home/.config/systemd/user"
    fi
    
    for service in "${SERVICES[@]}"; do
        rm -f "$user_service_dir/${service}.service"
        log_success "Removed ${service}.service"
    done
    
    # Reload user systemd daemon
    if [[ -n "${SUDO_USER:-}" ]]; then
        # Running under sudo - need to reload as the original user
        sudo -u "$SERVICE_USER" XDG_RUNTIME_DIR="/run/user/$(id -u "$SERVICE_USER")" systemctl --user daemon-reload || true
        # Extra: forcibly stop any lingering services
        for service in "${SERVICES[@]}"; do
            sudo -u "$SERVICE_USER" XDG_RUNTIME_DIR="/run/user/$(id -u "$SERVICE_USER")" systemctl --user reset-failed "${service}.service" || true
            sudo -u "$SERVICE_USER" XDG_RUNTIME_DIR="/run/user/$(id -u "$SERVICE_USER")" systemctl --user stop "${service}.service" || true
        done
    elif [[ "$SERVICE_USER" == "$(whoami)" ]]; then
        systemctl --user daemon-reload || true
        for service in "${SERVICES[@]}"; do
            systemctl --user reset-failed "${service}.service" || true
            systemctl --user stop "${service}.service" || true
        done
    else
        sudo -u "$SERVICE_USER" systemctl --user daemon-reload || true
        for service in "${SERVICES[@]}"; do
            sudo -u "$SERVICE_USER" systemctl --user reset-failed "${service}.service" || true
            sudo -u "$SERVICE_USER" systemctl --user stop "${service}.service" || true
        done
    fi
    
    # Remove installation directory (requires root)
    if [[ -d "$INSTALL_PREFIX" ]]; then
        if [[ $EUID -eq 0 ]]; then
            rm -rf "$INSTALL_PREFIX"
            log_success "Removed installation directory $INSTALL_PREFIX"
        else
            log_warning "Need root privileges to remove $INSTALL_PREFIX"
            log_info "Run: sudo rm -rf $INSTALL_PREFIX"
        fi
    fi
    
    log_success "Uninstall completed"
}

# Parse command line arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help)
            usage
            exit 0
            ;;
        -p|--prefix)
            INSTALL_PREFIX="$2"
            shift 2
            ;;
        -u|--user)
            SERVICE_USER="$2"
            shift 2
            ;;
        install|service|start|stop|restart|status|uninstall|help)
            COMMAND="$1"
            shift
            break
            ;;
        *)
            log_error "Unknown option: $1"
            usage
            exit 1
            ;;
    esac
done

# Check if command was provided
if [[ -z "${COMMAND:-}" ]]; then
    log_error "No command specified"
    usage
    exit 1
fi

# Show help
if [[ "$COMMAND" == "help" ]]; then
    usage
    exit 0
fi

# Main execution
case "$COMMAND" in
    install)
        # Only check root if installing to system directory
        if [[ "$INSTALL_PREFIX" == /opt/* ]] || [[ "$INSTALL_PREFIX" == /usr/* ]]; then
            check_root_for_install
        fi
        install_binaries
        ;;
    service)
        setup_services
        ;;
    start)
        start_services
        ;;
    stop)
        stop_services
        ;;
    restart)
        restart_services
        ;;
    status)
        check_status
        ;;
    uninstall)
        uninstall
        ;;
    *)
        log_error "Unknown command: $COMMAND"
        usage
        exit 1
        ;;
esac
