#version 330 core
out vec4 FragColor;

// Ulazna varijabla iz vertex shadera.
// Vrijednost 'vertColor' ovdje NIJE ista kao na vrhu,
// već je rezultat interpolacije (miješanja) boja s 3 vrha trokuta.
in vec3 vertColor;

void main()
{
    // Jednostavno postavi interpoliranu boju kao konačnu boju piksela.
    FragColor = vec4(vertColor, 1.0);
}