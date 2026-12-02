echo Test an executable.
echo Usage: sh test.sh [executable path] [arguments]

# Check if executable is specified
if [ "$#" -lt "1" ]; then
  echo "Specify an executable."
  exit 1
fi
executable=$1

# Deploy Mesa3D software OpenGL driver on Windows when no working display driver is available (CI runners)
case "$(uname -s)" in
MINGW*|MSYS*)
  exe_dir=$(dirname "${executable}")
  if ! [ -f "${exe_dir}/opengl32.dll" ] && command -v powershell.exe >/dev/null 2>&1; then
    if powershell.exe -NoProfile -Command "\$real = Get-CimInstance Win32_VideoController | Where-Object { \$_.Name -and \$_.Name -notmatch 'Basic Display Adapter' }; if (\$real) { exit 1 } else { exit 0 }"; then
      if command -v 7z >/dev/null 2>&1; then
        mesa_version=26.2.5
        mesa_dir=$(mktemp -d)
        echo "No working display driver found, deploying Mesa3D software OpenGL driver"
        curl -L -o ${mesa_dir}/mesa.7z https://github.com/pal1000/mesa-dist-win/releases/download/${mesa_version}/mesa3d-${mesa_version}-release-msvc.7z
        7z x ${mesa_dir}/mesa.7z -o${mesa_dir}/mesa >/dev/null
        cp ${mesa_dir}/mesa/x64/*.dll ${exe_dir}/
        rm -rf ${mesa_dir}
      else
        echo "7z not found, cannot deploy Mesa3D software OpenGL driver"
      fi
    else
      echo "Working display driver found, skipping Mesa3D software OpenGL deployment"
    fi
  fi
  ;;
esac

# Start application
echo "Starting ${executable}..."
./${executable} $2 $3 $4 &
if ! [ $? -eq 0 ]; then
  exit 2
fi

# Determine process id
pid=$!

echo "Waiting for ${executable} to run"
sleep 10

# Check if app is running
kill -0 ${pid}
if ! [ $? -eq 0 ]; then
  echo "App has shut down."
  exit 2
fi

# Try to close app
echo "Trying to close ${executable}"
kill ${pid}
if ! [ $? -eq 0 ]; then
  echo "Failed to close ${executable}"
  exit 2
fi
sleep 10

# Check if app is closed
echo "Checking if app is closed."
kill -0 ${pid}
if ! [ $? -eq 1 ]; then
  echo "${executable} is still running despite trying to close it."
  exit 2
fi
echo "${executable} successfully closed."


