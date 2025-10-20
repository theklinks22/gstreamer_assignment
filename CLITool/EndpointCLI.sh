#!/bin/bash

# Check if command argument is provided
if [ $# -eq 0 ]; then
    echo "Usage: $0 <command>"
    echo "Available commands: init, play, stop, enable, disable, status"
    exit 1
fi

help_screen() {
    echo "Usage: $0 <command>"
    echo "Available commands:"
    echo "  init     - Initialize the Virtual Camera"
    echo "  play     - Start playing the media stream"
    echo "  stop     - Stop the media stream"
    echo "  enable   - Tells the Virtual Camera to start streaming"
    echo "  disable  - Tells the Virtual Camera to stop streaming"
    echo "  status   - Get the current status of the Virtual Camera"
}

if [ "$1" = "help" ]; then
    help_screen
    exit 0
fi

SOCKET="/tmp/endpointservice.sock"
COMMAND="$1"
REQ="{\"command\":\"$COMMAND\"}"

echo "Sending command: $COMMAND"

# Send command and capture response
RESPONSE=$(echo "$REQ" | socat -t 2 - UNIX-CONNECT:"$SOCKET" 2>/dev/null)

# Check if we got a response
if [ -z "$RESPONSE" ]; then
    echo "ERROR: No response from EndpointService. Is the service running?"
    exit 1
fi

# echo "Raw response: $RESPONSE"

# Parse JSON response to check for success or error
if echo "$RESPONSE" | grep -q '"success"'; then
    # For status command, show the camera status in a cleaner format
    if [ "$COMMAND" = "status" ]; then
        echo "SUCCESS:"
        
        # Extract camera_status and streaming directly from the escaped JSON in the response
        CAMERA_STATUS=$(echo "$RESPONSE" | sed -n 's/.*\\"camera_status\\":\\"\([^\\]*\)\\".*/\1/p')
        STREAMING_STATUS=$(echo "$RESPONSE" | sed -n 's/.*\\"streaming\\":\\"\([^\\]*\)\\".*/\1/p')
        
        echo "Camera Status: camera_status: $CAMERA_STATUS -- streaming: $STREAMING_STATUS"
    else
        # Extract success message for other commands
        SUCCESS_MSG=$(echo "$RESPONSE" | sed -n 's/.*"success":"\([^"]*\)".*/\1/p')
        echo "SUCCESS: $SUCCESS_MSG"
    fi
    exit 0
elif echo "$RESPONSE" | grep -q '"error"'; then
    # Extract error message
    ERROR_MSG=$(echo "$RESPONSE" | sed -n 's/.*"error":"\([^"]*\)".*/\1/p')
    
    # Check if it's an unknown command error and show help
    if [ "$ERROR_MSG" = "Unknown command" ]; then
        echo "ERROR: $ERROR_MSG"
        echo ""
        help_screen
    else
        echo "ERROR: $ERROR_MSG"
    fi
    exit 1
else
    echo "WARNING: Unexpected response format"
    echo "Response: $RESPONSE"
    exit 1
fi