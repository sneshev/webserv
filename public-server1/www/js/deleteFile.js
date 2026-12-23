function deleteFile() {
    const filename = document.getElementById('file-name').value.trim();
    const response = document.getElementById('server-response-delete');

    response.innerText = "";

    if (!filename) {
        response.innerText = "Enter filename";
        return;
    }

    fetch('/uploads/' + encodeURIComponent(filename), {
        method: 'DELETE'
    })
    .then(function(serverResponse) {
        if (serverResponse.ok) {
            response.innerText = "File deleted successfully!";
        } else if (serverResponse.status === 404) {
            response.innerText = "File not found.";
        } else {
            response.innerText = "Failed to delete file. Error " + serverResponse.status;
        }
    })
    .catch(function(error) {
        response.innerText = "Couldn't connect to server";
    });
}
