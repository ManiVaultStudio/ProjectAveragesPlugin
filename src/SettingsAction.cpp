#include "SettingsAction.h"
#include "QtTooltipKit.h"

using namespace mv;

SettingsAction::SettingsAction(QObject* parent) :
    GroupAction(parent, "SettingsAction", true),
    _averageDatasetPickerAction(this,"Averages Point Dataset"),
	_autoUpdateAction(this, "Auto Update Action"),
	_updateTriggerAction(this, "Update Trigger Action"),
	_averagesClusterDatasetPickerAction(this, "Averages Cluster Dataset"),
	_positionClusterDatasetPickerAction(this, "Position Cluster Dataset"),
	_averagesPointDatasetDimensionsPickerAction(this, "Averages Dataset Dimension"),
    _exportToCSVAction(this, "Export")
    
{
    setText("Settings");
    setSerializationName("ProjectAveragesPlugin:Settings");
	_averageDatasetPickerAction.setSerializationName("ProjectAveragesPlugin:AverageDatasetPickerAction");
	_autoUpdateAction.setSerializationName("ProjectAveragesPlugin:AutoUpdateAction");
	_averagesClusterDatasetPickerAction.setSerializationName("ProjectAveragesPlugin:AveragesClusterDatasetPickerAction");
	_positionClusterDatasetPickerAction.setSerializationName("ProjectAveragesPlugin:PositionClusterDatasetPickerAction");
	_averagesPointDatasetDimensionsPickerAction.setSerializationName("ProjectAveragesPlugin:AveragesPointDatasetDimensionsPickerAction");

	
    _averageDatasetPickerAction.setFilterFunction([this](mv::Dataset<DatasetImpl> dataset) -> bool {
        return dataset->getDataType() == PointType;
        });
    
    _averagesClusterDatasetPickerAction.setFilterFunction([this](mv::Dataset<DatasetImpl> dataset) -> bool {
        return dataset->getDataType() == ClusterType;
        });
    _positionClusterDatasetPickerAction.setFilterFunction([this](mv::Dataset<DatasetImpl> dataset) -> bool {
        return dataset->getDataType() == ClusterType;
        });
    _averageDatasetPickerAction.setIconByName("database");
    qttooltipkit::set(_averageDatasetPickerAction, tr("Averages point dataset"),
        tr("Select the point dataset containing the calculated averages."));
	_averagesClusterDatasetPickerAction.setIconByName("layer-group");
    qttooltipkit::set(_averagesClusterDatasetPickerAction, tr("Averages clusters"),
        tr("Choose the cluster dataset that identifies each average."));
	_positionClusterDatasetPickerAction.setIconByName("layer-group");
    qttooltipkit::set(_positionClusterDatasetPickerAction, tr("Position clusters"),
        tr("Choose the clusters used to position or align the displayed averages."));
	qttooltipkit::set(_autoUpdateAction, tr("Automatic update"),
        tr("Recalculate the averages when the selected source data changes."));
	_updateTriggerAction.setIconByName("sync-alt");
    qttooltipkit::set(_updateTriggerAction, tr("Update averages"),
        tr("Recalculate the averages and refresh the linked chart datasets now."));
	qttooltipkit::set(_averagesPointDatasetDimensionsPickerAction, tr("Average dimensions"),
        tr("Select which numeric dimensions are included in the averages."));
    _exportToCSVAction.setIconByName("file-csv");
    qttooltipkit::set(_exportToCSVAction, tr("Export CSV"),
        tr("Save the mapped average values and labels to a CSV file."));

    addAction(&_averageDatasetPickerAction);
	addAction(&_averagesClusterDatasetPickerAction);
    addAction(&_positionClusterDatasetPickerAction);
	addAction(&_averagesPointDatasetDimensionsPickerAction);
	addAction(&_autoUpdateAction);
    addAction(&_updateTriggerAction);
    addAction(&_exportToCSVAction);
}


void SettingsAction::fromVariantMap(const QVariantMap& variantMap)
{
    WidgetAction::fromVariantMap(variantMap);
    _averageDatasetPickerAction.fromParentVariantMap(variantMap);
    _averagesClusterDatasetPickerAction.fromParentVariantMap(variantMap);
    _positionClusterDatasetPickerAction.fromParentVariantMap(variantMap);
    _averagesPointDatasetDimensionsPickerAction.fromParentVariantMap(variantMap);
    _autoUpdateAction.fromParentVariantMap(variantMap);
}

QVariantMap SettingsAction::toVariantMap() const
{
    QVariantMap variantMap = WidgetAction::toVariantMap();
    _averageDatasetPickerAction.insertIntoVariantMap(variantMap);
    _averagesClusterDatasetPickerAction.insertIntoVariantMap(variantMap);
    _positionClusterDatasetPickerAction.insertIntoVariantMap(variantMap);
    _averagesPointDatasetDimensionsPickerAction.insertIntoVariantMap(variantMap);
    _autoUpdateAction.insertIntoVariantMap(variantMap);

    return variantMap;
}
