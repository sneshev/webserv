function uploadFile() {
    const fileInput = document.getElementById('upload-file');
    const file = fileInput.files[0];
    const response = document.getElementById('server-response-upload');

    if (!file) {
        response.innerText = "Select a file";
        return;
    }

    const formData = new FormData();
    formData.append('upload-file', file);

    fetch('/uploads/', {
        method: 'POST',
        body: formData
    })
    .then(function(serverResponse) {
        if (serverResponse.ok) {
            response.innerText = "File uploaded";
            fileInput.value = "";
        } else if (serverResponse.status === 409) {
            response.innerText = "File " + file.name + " already exists";
        } else {
            response.innerText = "Failed to upload file. Error " + serverResponse.status;
        }
    })
    .catch(function(error) {
        response.innerText = "Couldn't connect to server";
    });
}
