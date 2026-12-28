window.onload = function() {
  // Swagger UI 5.36.0. Local OpenAPI document, no remote validation.
  window.ui = SwaggerUIBundle({
    url: "/openapi.yaml",
    validatorUrl: null,
    defaultModelsExpandDepth: -1,
    docExpansion: "list",
    dom_id: '#swagger-ui',
    deepLinking: true,
    presets: [
      SwaggerUIBundle.presets.apis,
      SwaggerUIStandalonePreset
    ],
    plugins: [
      SwaggerUIBundle.plugins.DownloadUrl
    ],
    layout: "StandaloneLayout"
  });

};
