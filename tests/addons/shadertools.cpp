#include <QCoreApplication>
#include <rhi/qshaderbaker.h>

#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QShaderBaker baker;
    baker.setGeneratedShaderVariants({QShader::StandardShader});
    baker.setGeneratedShaders({{QShader::SpirvShader, QShaderVersion(100)},
                               {QShader::GlslShader, QShaderVersion(330)}});
    baker.setSourceString("#version 440\nvoid main() { gl_Position = vec4(0, 0, 0, 1); }",
                          QShader::VertexStage);
    const QShader shader = baker.bake();
    if (!shader.isValid()) {
        std::fprintf(stderr, "%s\n", qPrintable(baker.errorMessage()));
        return 1;
    }
    return shader.availableShaders().size() == 2 ? 0 : 2;
}
