#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

// Izlazna varijabla koja se šalje fragment shaderu
// GPU će automatski interpolirati ovu vrijednost za svaki piksel.
out vec3 vertColor;

// Uniform varijable poslane iz C++ koda
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 objectColor;
uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 viewPos;

void main()
{
    // 1. Transformiraj poziciju vrha i normalu u "world space"
    // FragPos je pozicija vrha u svijetu
    vec3 FragPos = vec3(model * vec4(aPos, 1.0));
    // Normal je smjer normale u svijetu
    vec3 Normal = mat3(transpose(inverse(model))) * aNormal;

    // 2. Izračunaj sve komponente osvjetljenja ZA OVAJ JEDAN VRH

    // Ambient komponenta (bazno, sveprisutno svjetlo)
    float ambientStrength = 0.05;
    vec3 ambient = ambientStrength * lightColor;

    // Diffuse komponenta (svjetlo koje ovisi o kutu)
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    // Specular komponenta (odsjaj)
    float specularStrength = 1.0;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 128);
    vec3 specular = specularStrength * spec * lightColor;

    // 3. Zbroji sve komponente i pomnoži s bojom objekta
    // Ovo je KONAČNA BOJA za ovaj jedan vrh.
    vertColor = (ambient + diffuse + specular) * objectColor;

    // 4. Transformiraj poziciju vrha u "clip space" za renderiranje
    gl_Position = projection * view * vec4(FragPos, 1.0);
}