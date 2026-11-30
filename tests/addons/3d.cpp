#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DExtras/QCuboidMesh>
#include <Qt3DExtras/QCuboidGeometry>

#include <QGuiApplication>
#include <QVector3D>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    Qt3DCore::QEntity entity;
    auto *mesh = new Qt3DExtras::QCuboidMesh(&entity);
    auto *transform = new Qt3DCore::QTransform(&entity);
    entity.addComponent(mesh);
    entity.addComponent(transform);
    transform->setTranslation(QVector3D(2.0f, -1.0f, 3.0f));
    if (entity.components().size() != 2
        || transform->matrix().map(QVector3D()) != transform->translation()) {
        return 1;
    }

    Qt3DExtras::QCuboidGeometry geometry;
    const auto *position = geometry.positionAttribute();
    const auto before = position->buffer()->data();
    if (position->count() != 24 || geometry.indexAttribute()->count() != 36 || before.isEmpty())
        return 2;
    geometry.setXExtent(2.0f);
    const auto after = position->buffer()->data();
    return after.size() == before.size() && after != before ? 0 : 3;
}
