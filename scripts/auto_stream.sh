#!/bin/bash

set -e  # Exit on any error

# Configuration
SERVICES=("cameraservice" "endpointservice")
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
DEPLOY_SCRIPT="$PROJECT_ROOT/deployment/deploy.sh"
CLI_TOOL="$PROJECT_ROOT/CLITool/EndpointCLI.sh"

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

# Function to check if a systemd user service exists
service_exists() {
    local service_name="$1"
    local user_service_dir="$HOME/.config/systemd/user"
    [[ -f "$user_service_dir/${service_name}.service" ]]
}

# Function to check if a systemd user service is running
service_is_running() {
    local service_name="$1"
    systemctl --user is-active --quiet "${service_name}.service" 2>/dev/null
}

# Function to check if services are properly set up
check_services_setup() {
    log_info "Checking service setup..."
    
    local services_exist=true
    for service in "${SERVICES[@]}"; do
        if ! service_exists "$service"; then
            log_warning "Service $service not found in user systemd"
            services_exist=false
        else
            log_success "Service $service found"
        fi
    done
    
    echo "$services_exist"
}

# Function to check if services are running
check_services_running() {
    log_info "Checking service status..."
    
    local all_running=true
    for service in "${SERVICES[@]}"; do
        if service_is_running "$service"; then
            log_success "Service $service is running"
        else
            log_warning "Service $service is not running"
            all_running=false
        fi
    done
    
    echo "$all_running"
}

# Function to setup services using deployment script
setup_services() {
    log_info "Setting up services using deployment script..."
    
    if [[ ! -f "$DEPLOY_SCRIPT" ]]; then
        log_error "Deployment script not found at $DEPLOY_SCRIPT"
        exit 1
    fi
    
    # Make deployment script executable
    chmod +x "$DEPLOY_SCRIPT"
    
    # Run service setup
    log_info "Running: $DEPLOY_SCRIPT service"
    "$DEPLOY_SCRIPT" service
    
    log_success "Services setup completed"
}

# Function to start services using deployment script
start_services() {
    log_info "Starting services using deployment script..."
    
    # Run service start
    log_info "Running: $DEPLOY_SCRIPT start"
    "$DEPLOY_SCRIPT" start
    
    log_success "Services started"
}

# Function to run the streaming sequence
run_streaming_sequence() {
    log_info "Starting streaming sequence..."
    
    if [[ ! -f "$CLI_TOOL" ]]; then
        log_error "CLI tool not found at $CLI_TOOL"
        exit 1
    fi
    
    # Make CLI tool executable
    chmod +x "$CLI_TOOL"
    
    # Initialize the Virtual Camera
    log_info "Initializing Virtual Camera..."
    "$CLI_TOOL" init
    
    # Enable the Virtual Camera
    log_info "Enabling Virtual Camera..."
    "$CLI_TOOL" enable
    
    # Start playing
    log_info "Starting media stream..."
    "$CLI_TOOL" play
}

# Main execution
main() {
    log_info "Starting Gstreamer Project Auto Run Script"
    
    # Check if services exist
    services_exist=$(check_services_setup)
    
    if [[ "$services_exist" != "true" ]]; then
        log_info "Services not found, setting up..."./de
        setup_services
    else
        log_success "All services are properly set up"
    fi
    
    # Check if services are running
    services_running=$(check_services_running)
    
    if [[ "$services_running" != "true" ]]; then
        log_info "Some services not running, starting..."
        start_services
        
        # Give services a moment to start up
        log_info "Waiting for services to fully start..."
        sleep 3
    else
        log_success "All services are already running"
    fi
    
    # Run the streaming sequence
    run_streaming_sequence
    
    log_success "Auto run script completed successfully!"
}

# Run main function
main "$@"